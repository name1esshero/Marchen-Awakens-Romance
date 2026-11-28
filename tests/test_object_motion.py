"""Exercise the recovered object-motion task constructors and callbacks."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]

HARNESS = r'''
#include "object_motion.h"
#include <assert.h>
#include <string.h>

struct TaskManager gMainTaskManager;
static union { struct EngineTask task; u8 bytes[128]; } storage;
static void (*createdCallback)(struct EngineTask *);
static u32 createdSize, *createdCompletion;
static int finished, interpolations;
static s32 lastFrames, lastMode, lastCount;
static const s16 *lastFrom, *lastTo;
static s16 *lastOut;
static u32 *lastDone;

struct EngineTask *CreateTask(struct TaskManager *manager, void (*callback)(struct EngineTask *),
                              u32 queue, u32 *completion, u32 size)
{
    assert(manager == &gMainTaskManager && queue == 0);
    memset(storage.bytes, 0, sizeof(storage.bytes));
    createdCallback = callback;
    createdCompletion = completion;
    createdSize = size;
    storage.task.completion = completion;
    storage.task.priority = 7;
    return &storage.task;
}

struct EngineTask *CreateInterpolationTask(struct TaskManager *manager, s32 delay,
    s32 frames, s32 mode, s32 count, const s16 *from, const s16 *to, s16 *out,
    u32 queue, s32 unknown, u32 *done)
{
    assert(manager == &gMainTaskManager && delay == 0 && queue == 7 && unknown == 0);
    interpolations++;
    lastFrames = frames; lastMode = mode; lastCount = count;
    lastFrom = from; lastTo = to; lastOut = out; lastDone = done;
    return 0;
}

void FinishTask(struct EngineTask *task) { assert(task == &storage.task); finished++; }

/* Callees of the object move task, which this test covers in
 * test_wait_and_slot_tasks.py; linked here only because the whole file is. */
u8 *gSecondaryRuntime;
s32 RuntimeObjectGetField1A(u32 group, u32 slot) { return 0; }
s32 RuntimeObjectGetField1E(u32 group, u32 slot) { return 0; }
void RuntimeObjectSetFixed18(u32 group, u32 slot, s32 value) {}
void RuntimeObjectSetFixed1C(u32 group, u32 slot, s32 value) {}
u32 GameStateGetField424C(void) { return 0; }
u32 GameStateGetField4250(void) { return 0; }

int main(void)
{
    static struct MotionObject object;
    static const s16 path[4] = {10, -20, 300, 400};
    static const s16 target[2] = {-5, 6};
    struct ObjectPathTaskState *path_state;
    struct ObjectMotionTaskState *motion_state;
    u32 completion = 0;

    /* Path A jumps to the path start and interpolates in mode 2. */
    CreateObjectPathTaskA(&object, path, &completion);
    path_state = (struct ObjectPathTaskState *)(&storage.task + 1);
    assert(createdCallback == ObjectPathTaskA && createdCompletion == &completion);
    assert(object.position1D4.axes.x == 10 && object.position1D4.axes.y == -20);
    assert(path_state->start[0] == 10 && path_state->start[1] == -20);
    assert(path_state->end[0] == 300 && path_state->end[1] == 400);
    ObjectPathTaskA(&storage.task);
    assert(interpolations == 1 && lastFrames == 32 && lastMode == INTERPOLATION_MODE_2 && lastCount == 2);
    assert(lastFrom == path_state->start && lastTo == path_state->end && lastOut == path_state->current);
    assert(lastDone == &path_state->done && storage.task.stage == 16 && finished == 0);
    path_state->current[0] = 123; path_state->current[1] = -321;
    ObjectPathTaskA(&storage.task);
    assert(interpolations == 1 && object.position1D4.axes.x == 123 && object.position1D4.axes.y == -321);
    path_state->done = 1;
    ObjectPathTaskA(&storage.task);
    assert(finished == 1 && completion == (u32)-1);

    /* Path B starts from the current position, mode 1, without a completion word. */
    object.position1D4.axes.x = 50; object.position1D4.axes.y = 60;
    CreateObjectPathTaskB(&object, target, 0);
    path_state = (struct ObjectPathTaskState *)(&storage.task + 1);
    assert(path_state->start[0] == 50 && path_state->start[1] == 60);
    assert(path_state->end[0] == -5 && path_state->end[1] == 6);
    ObjectPathTaskB(&storage.task);
    assert(lastMode == INTERPOLATION_MODE_1);
    path_state->done = 1;
    ObjectPathTaskB(&storage.task);
    assert(finished == 2);

    /* Motion A and B interpolate one field each. */
    CreateObjectMotionTaskA(&object, &completion);
    motion_state = (struct ObjectMotionTaskState *)(&storage.task + 1);
    assert(object.field18 == 120 && object.field1A == -32);
    assert(motion_state->value04 == -32 && motion_state->value08 == 24);
    ObjectMotionTaskA(&storage.task);
    assert(lastFrames == 32 && lastMode == INTERPOLATION_MODE_2 && lastCount == 1);
    motion_state->current06 = 9;
    ObjectMotionTaskA(&storage.task);
    assert(object.field1A == 9);

    object.flags27 = 0;
    CreateObjectMotionTaskB(&object, &completion);
    motion_state = (struct ObjectMotionTaskState *)(&storage.task + 1);
    assert(object.flags27 == MOTION_OBJECT_FLAG_2 && motion_state->value04 == 256);
    ObjectMotionTaskB(&storage.task);
    assert(lastFrames == 16 && lastMode == INTERPOLATION_MODE_0);
    motion_state->current06 = 77; motion_state->done = 1;
    ObjectMotionTaskB(&storage.task);
    assert(object.field2E == 77 && finished == 3);

    /* The +0x312 family: 16-frame paths into block310's pair. */
    CreateObjectPathTaskC(&object, path, &completion);
    path_state = (struct ObjectPathTaskState *)(&storage.task + 1);
    assert(createdCallback == ObjectPathTaskC);
    assert(object.block310.axes.x == 10 && object.block310.axes.y == -20);
    ObjectPathTaskC(&storage.task);
    assert(lastFrames == 16 && lastMode == INTERPOLATION_MODE_2 && lastCount == 2);
    path_state->current[0] = 1; path_state->current[1] = 2;
    ObjectPathTaskC(&storage.task);
    assert(object.block310.axes.x == 1 && object.block310.axes.y == 2);
    CreateObjectPathTaskD(&object, target, 0);
    path_state = (struct ObjectPathTaskState *)(&storage.task + 1);
    assert(path_state->start[0] == 1 && path_state->end[1] == 6);
    ObjectPathTaskD(&storage.task);
    assert(lastFrames == 16 && lastMode == INTERPOLATION_MODE_1);
    CreateObjectMotionTaskC(&object, 0);
    ObjectMotionTaskC(&storage.task);
    assert(lastFrames == 16 && lastMode == INTERPOLATION_MODE_2 && lastCount == 1);
    CreateObjectMotionTaskD(&object, 0);
    ObjectMotionTaskD(&storage.task);
    assert(lastFrames == 16 && lastMode == INTERPOLATION_MODE_0);
    return 0;
}
'''


class ObjectMotionTests(unittest.TestCase):
    def test_constructors_and_callbacks(self):
        with tempfile.TemporaryDirectory() as temp:
            folder = Path(temp)
            (folder / 'test.c').write_text(HARNESS)
            exe = folder / 'test'
            subprocess.run(['gcc', '-O2', '-D', 'AT(x)=', '-I' + str(ROOT / 'include'),
                            str(folder / 'test.c'), str(ROOT / 'src/object_motion.c'),
                            '-o', str(exe)], check=True)
            subprocess.run([str(exe)], check=True)


if __name__ == '__main__':
    unittest.main()
