"""Exercise the linear interpolation task callbacks on the host."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]

PROGRAM = r'''
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include "interpolation.h"

struct TaskManager gMainTaskManager;
u8 gIwramBase[0x4000] __attribute__((aligned(8)));
static int heapFrees;
static void *blendContext;
static u16 blendFrom[4], blendTo[4];
static s32 blendWeight, blendCount;
static u32 blendArg;
static int blendCalls;
static struct EngineTask *lastCreated;
static void (*lastCallback)(struct EngineTask *);
static u32 lastQueue, lastSize;

void *HeapAlloc(struct Heap *heap, u32 size)
{
    return malloc(size);
}

void HeapFree(struct Heap *heap, void *allocation)
{
    heapFrees++;
    free(allocation);
}

void CpuCopy(void *dest, const void *src, u32 size)
{
    memcpy(dest, src, size);
}

struct EngineTask *CreateTask(struct TaskManager *manager, void (*callback)(struct EngineTask *),
                              u32 queue, u32 *completion, u32 size)
{
    struct EngineTask *task = calloc(1, sizeof(*task) + 64);
    task->state = 1;
    task->callback = callback;
    task->completion = completion;
    if (completion)
        *completion = 0;
    lastCreated = task;
    lastCallback = callback;
    lastQueue = queue;
    lastSize = size;
    return task;
}

static s16 fieldValues[3] = {100, 120, 140};
static s32 setCalls;

void SpriteRuntimeGetFields8C4(s16 *first, s16 *second, s16 *third)
{
    *first = fieldValues[0];
    *second = fieldValues[1];
    *third = fieldValues[2];
}

void SpriteRuntimeSetFields8C4(s32 first, s32 second, s32 third)
{
    setCalls++;
    fieldValues[0] = first;
    fieldValues[1] = second;
    fieldValues[2] = third;
}

void sub_080807A8(void *context, u16 *from, u16 *to, u32 arg, s32 blend, s32 count)
{
    blendCalls++;
    blendContext = context;
    memcpy(blendFrom, from, count * 2);
    memcpy(blendTo, to, count * 2);
    blendArg = arg;
    blendWeight = blend;
    blendCount = count;
}
static struct EngineTask *childTask;
static struct EngineTask *createdChild;
static int createCalls;
static s16 createdFrames, createdCount;
static const s16 *createdFrom, *createdTo;
static s16 *createdOut;
static u32 *createdDone;

void FinishTask(struct EngineTask *task)
{
    if (task->state == 1)
        task->state = -1;
}

struct EngineTask *CreateLinearInterpolationTask(s16 frames, s16 count, const s16 *from,
                                                 const s16 *to, s16 *out, u32 *done)
{
    createCalls++;
    createdFrames = frames;
    createdCount = count;
    createdFrom = from;
    createdTo = to;
    createdOut = out;
    createdDone = done;
    *done = 0;
    return createdChild;
}

static struct EngineTask *NewTask(size_t payload, u32 *completion)
{
    struct EngineTask *task = calloc(1, sizeof(*task) + payload);
    task->state = 1;
    task->completion = completion;
    return task;
}

static void TestLinear(void)
{
    static const s16 from[2] = {0, 100};
    static const s16 to[2] = {10, -20};
    s16 out[2] = {0, 100};
    u32 completion = 0;
    struct EngineTask *task = NewTask(sizeof(struct LinearInterpolationState) + 4 * 4, &completion);
    struct LinearInterpolationState *state = (struct LinearInterpolationState *)(task + 1);
    s32 i;

    state->frames = 3;
    state->count = 2;
    state->from = from;
    state->to = to;
    state->out = out;
    for (i = 0; i < 2; i++)
    {
        state->steps[i] = ((to[i] - from[i]) << 16) / 3;
        state->steps[2 + i] = from[i] << 16;
    }
    LinearInterpolationTask(task);
    assert(out[0] == 3 && out[1] == 60 && state->frames == 2 && task->state == 1);
    LinearInterpolationTask(task);
    assert(out[0] == 6 && out[1] == 20 && completion == 0);
    LinearInterpolationTask(task);
    /* 10/3 per frame truncates; the last frame writes the exact end value. */
    assert(out[0] == 10 && out[1] == -20);
    assert(completion == (u32)-1 && task->state == -1);
    free(task);

    /* A cancelled task finishes without touching its outputs. */
    completion = 0;
    task = NewTask(sizeof(struct LinearInterpolationState), &completion);
    state = (struct LinearInterpolationState *)(task + 1);
    state->count = 1;
    state->out = out;
    out[0] = 7;
    task->cancel = 1;
    LinearInterpolationTask(task);
    assert(task->state == -1 && out[0] == 7 && completion == 0);
    free(task);
}

static void TestDelayed(void)
{
    static const s16 from[1] = {1};
    static const s16 to[1] = {9};
    s16 out[1];
    u32 completion = 0;
    struct EngineTask *task = NewTask(sizeof(struct DelayedLinearInterpolationState), &completion);
    struct DelayedLinearInterpolationState *state =
        (struct DelayedLinearInterpolationState *)(task + 1);

    childTask = NewTask(0, NULL);
    createdChild = childTask;
    state->delay = 2;
    state->frames = 5;
    state->count = 1;
    state->from = from;
    state->to = to;
    state->out = out;

    DelayedLinearInterpolationTask(task);
    assert(createCalls == 0 && task->stage == 0 && state->delay == 1);
    DelayedLinearInterpolationTask(task);
    assert(createCalls == 1 && task->stage == 16 && state->child == childTask);
    assert(createdFrames == 5 && createdCount == 1 && createdFrom == from);
    assert(createdTo == to && createdOut == out && createdDone == &state->done);
    assert(task->state == 1);
    DelayedLinearInterpolationTask(task);
    assert(task->state == 1 && createCalls == 1);
    state->done = (u32)-1;
    DelayedLinearInterpolationTask(task);
    assert(task->state == -1 && completion == (u32)-1);

    /* Cancelling the wrapper cancels a running child... */
    task->state = 1;
    task->cancel = 1;
    state->done = 0;
    DelayedLinearInterpolationTask(task);
    assert(task->state == -1 && childTask->cancel == -1);

    /* ...but leaves a finished child alone. */
    task->state = 1;
    childTask->cancel = 0;
    state->done = (u32)-1;
    DelayedLinearInterpolationTask(task);
    assert(task->state == -1 && childTask->cancel == 0);
    free(childTask);
    free(task);
}

static void TestColorCycle(void)
{
    static const u16 colors[3] = {0x111, 0x222, 0x333};
    static int contextObject;
    u32 completion = 0;
    struct EngineTask *task;
    struct ColorCycleState *state;

    *(void **)(gIwramBase + ARCHIVE_RENDER_CONTEXT_OFFSET) = &contextObject;
    task = CreateColorCycleTask(0, colors, 0xDEAD, 0x55, 3, &completion);
    assert(task == lastCreated && lastCallback == ColorCycleTask && lastQueue == 3);
    assert(lastSize == sizeof(struct ColorCycleState));
    state = (struct ColorCycleState *)(task + 1);
    assert(state->frames == 1 && state->count == 3 && state->arg == 0x55);
    assert(state->colors != colors);
    assert(state->colors[0] == 0x111 && state->colors[1] == 0x222 && state->colors[2] == 0x333);
    assert(state->next[0] == 0x222 && state->next[1] == 0x333 && state->next[2] == 0x111);

    createdChild = NULL;
    createCalls = 0;
    ColorCycleTask(task);
    assert(createCalls == 1 && createdFrames == 1 && createdCount == 1);
    assert(*createdFrom == 255 && *createdTo == 0 && createdOut == &state->blend);
    assert(createdDone == &state->done && task->stage == 16);
    assert(blendCalls == 1 && blendContext == &contextObject && blendArg == 0x55);
    assert(blendCount == 3 && blendFrom[0] == 0x111 && blendTo[0] == 0x222);

    /* When the blend finishes, both arrays rotate and the next blend starts. */
    state->blend = 0;
    state->done = (u32)-1;
    ColorCycleTask(task);
    assert(createCalls == 2 && blendCalls == 3 && task->stage == 16);
    assert(state->colors[0] == 0x222 && state->colors[2] == 0x111);
    assert(state->next[0] == 0x333 && state->next[2] == 0x222);
    assert(blendFrom[0] == 0x222 && blendTo[0] == 0x333 && completion == 0);

    /* Cancelling with -2 reports completion and frees both arrays. */
    heapFrees = 0;
    task->cancel = -2;
    ColorCycleTask(task);
    assert(task->state == -1 && completion == (u32)-1 && heapFrees == 2);
    free(task);

    /* Any other cancel value finishes without reporting completion. */
    completion = 0;
    task = CreateColorCycleTask(4, colors, 0, 0, 3, &completion);
    state = (struct ColorCycleState *)(task + 1);
    assert(state->frames == 4);
    task->cancel = 1;
    ColorCycleTask(task);
    assert(task->state == -1 && completion == 0);
    free(task);
}

#define MOSAIC (*(u16 *)(gIwramBase + 0x82A))

static void TestScreenFade(void)
{
    u32 completion = 0;
    struct EngineTask *task;
    struct ScreenFadeState *state;

    /* Zero frames apply the end state at once. */
    MOSAIC = 0x1234;
    assert(CreateScreenFadeTask(0, SCREEN_FADE_OUT, SCREEN_FADE_WHITE, 1, &completion) == NULL);
    assert(fieldValues[0] == 0x1FF && fieldValues[2] == 0x1FF && MOSAIC == 0);
    assert(completion == (u32)-1);
    assert(CreateScreenFadeTask(0, SCREEN_FADE_OUT, 0, 0, NULL) == NULL);
    assert(fieldValues[0] == 0 && fieldValues[1] == 0);
    assert(CreateScreenFadeTask(0, SCREEN_FADE_IN, 0, 0, NULL) == NULL);
    assert(fieldValues[0] == 256 && fieldValues[2] == 256);

    /* Fading out to white with mosaic interpolates four values. */
    fieldValues[0] = 100;
    fieldValues[1] = 120;
    fieldValues[2] = 140;
    completion = 0;
    task = CreateScreenFadeTask(8, SCREEN_FADE_OUT, SCREEN_FADE_WHITE, 1, &completion);
    assert(task == lastCreated && lastCallback == ScreenFadeTask && lastQueue == 1);
    assert(lastSize == sizeof(struct ScreenFadeState));
    state = (struct ScreenFadeState *)(task + 1);
    assert(state->frames == 8 && state->mode == 1 && state->color == 1 && state->mosaic == 1);
    createdChild = NULL;
    ScreenFadeTask(task);
    assert(createdFrames == 8 && createdCount == 4 && createdFrom == state->from);
    assert(createdTo == state->to && createdOut == state->current && createdDone == &state->done);
    assert(state->from[0] == 100 && state->from[2] == 140 && state->from[3] == 0);
    assert(state->to[0] == 0x1FF && state->to[3] == 15 && task->stage == 16);

    state->current[0] = 300;
    state->current[1] = 310;
    state->current[2] = 320;
    state->current[3] = 7;
    ScreenFadeTask(task);
    assert(fieldValues[0] == 300 && fieldValues[1] == 310 && fieldValues[2] == 320);
    assert(MOSAIC == 0x7777 && task->state == 1);
    state->done = (u32)-1;
    ScreenFadeTask(task);
    assert(MOSAIC == 0 && completion == (u32)-1 && task->state == -1);
    free(task);

    /* Fading in without mosaic interpolates three values toward normal. */
    task = CreateScreenFadeTask(4, SCREEN_FADE_IN, 0, 0, NULL);
    state = (struct ScreenFadeState *)(task + 1);
    MOSAIC = 0x1111;
    ScreenFadeTask(task);
    assert(createdCount == 3 && state->to[0] == 256 && state->to[1] == 256);
    assert(MOSAIC == 0x1111);

    /* Cancelling a fade-in restores normal brightness. */
    fieldValues[0] = 5;
    task->cancel = 1;
    ScreenFadeTask(task);
    assert(fieldValues[0] == 256 && task->state == -1);
    free(task);
}

int main(void)
{
    TestLinear();
    TestDelayed();
    TestColorCycle();
    TestScreenFade();
    return 0;
}
'''


class InterpolationTests(unittest.TestCase):
    def test_callbacks(self):
        source = (ROOT / 'src/interpolation.c').read_text()
        with tempfile.TemporaryDirectory() as temp:
            folder = Path(temp)
            (folder / 'test.c').write_text(source + PROGRAM)
            exe = folder / 'test'
            subprocess.run(['gcc', '-O2', '-D', 'AT(x)=', '-I' + str(ROOT / 'include'),
                            str(folder / 'test.c'), '-o', str(exe)], check=True)
            result = subprocess.run([str(exe)], capture_output=True, text=True)
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)

    def test_hidden_constructor_is_labelled(self):
        text = (ROOT / 'asm/code/code_0000C0.s').read_text()
        section = text[text.index('.section .rom.00003438'):]
        self.assertLess(section.index('CreateDelayedLinearInterpolationTask:'),
                        section.index('.4byte DelayedLinearInterpolationTask'))
        self.assertIn('.4byte LinearInterpolationTask', text)


if __name__ == '__main__':
    unittest.main()
