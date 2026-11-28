/*
 * Linear interpolation tasks: step halfword outputs from one set of values
 * to another over a number of frames, optionally after a delay.
 */
#include "gba/types.h"
#include "archive.h"
#include "heap.h"
#include "interpolation.h"
#include "task_manager.h"

#include "rom_section.h"

#define DELAYED_INTERPOLATION_STAGE_RUN 16
#define COLOR_CYCLE_STAGE_RUN 16
#define COLOR_CYCLE_BLEND_START 255
#define COLOR_CYCLE_BLEND_END 0
/* A task cancelled with this value also reports completion. */
#define TASK_CANCEL_AND_COMPLETE (-2)

extern u8 gIwramBase[];
extern void CpuCopy(void *dest, const void *src, u32 size);
/* Blend @count entries of @from toward @to by @blend (still assembly). */
extern void sub_080807A8(void *context, u16 *from, u16 *to, u32 arg, s32 blend, s32 count);

/**
 * @brief Count the delay down, then start the interpolation and wait for it.
 *
 * A cancelled wrapper cancels its child as well, unless the child has
 * already finished.
 */
AT("000034C4")
void DelayedLinearInterpolationTask(struct EngineTask *task)
{
    struct DelayedLinearInterpolationState *state =
        (struct DelayedLinearInterpolationState *)(task + 1);

    if (task->cancel)
    {
        if (state->child && !state->done)
            state->child->cancel = -1;
        FinishTask(task);
        return;
    }
    switch (task->stage)
    {
    case 0:
        if (--state->delay > 0)
            break;
        state->child = CreateLinearInterpolationTask(state->frames, state->count, state->from,
                                                     state->to, state->out, &state->done);
        task->stage = DELAYED_INTERPOLATION_STAGE_RUN;
        /* fallthrough */
    case DELAYED_INTERPOLATION_STAGE_RUN:
        if (state->done)
        {
            if (task->completion)
                *task->completion = -1;
            FinishTask(task);
        }
        break;
    }
}
AT("000034C4") const u8 DelayedLinearInterpolationTaskTail[2] = {0};

/**
 * @brief Add each step to its 16.16 value and write the integer part out.
 *
 * On the last frame, write the exact end values instead of the accumulated
 * ones. The first loop's explicit guard and do-while are what keep the
 * ROM's second load of @c count before the loop; a @c for loop shares the
 * load used to locate the value array.
 */
AT("0000363C")
void LinearInterpolationTask(struct EngineTask *task)
{
    struct LinearInterpolationState *state;
    s32 *steps;
    s32 *values;
    s32 i;

    if (task->cancel)
    {
        FinishTask(task);
        return;
    }
    state = (struct LinearInterpolationState *)(task + 1);
    steps = state->steps;
    values = &state->steps[state->count];
    if (state->count > 0)
    {
        i = 0;
        do
        {
            *values += *steps++;
            state->out[i] = *values++ >> 16;
            i = (s16)(i + 1);
        } while (i < state->count);
    }
    if (--state->frames > 0)
        return;
    for (i = 0; i < state->count; i = (s16)(i + 1))
        *state->out++ = *state->to++;
    if (task->completion)
        *task->completion = -1;
    FinishTask(task);
}

/**
 * @brief Allocate a color cycle over a copy of @p colors.
 *
 * The task owns two heap copies: the colors as given and the same colors
 * rotated left by one entry. ColorCycleTask() frees both.
 */
AT("00003944")
struct EngineTask *CreateColorCycleTask(s16 frames0, const u16 *colors, u32 unused, u32 arg,
                                        s32 count, u32 *done)
{
    s32 frames = frames0;
    struct EngineTask *task;
    struct ColorCycleState *state;
    u32 size;
    u16 first;
    const u16 *src;
    u16 *dst;
    s32 i, n;

    task = CreateTask(&gMainTaskManager, ColorCycleTask, 3, done, sizeof(struct ColorCycleState));
    if (task == NULL)
        return NULL;
    if (frames == 0)
        frames = 1;
    state = (struct ColorCycleState *)(task + 1);
    state->frames = frames;
    state->count = count;
    size = count * sizeof(u16);
    state->colors = HeapAlloc(NULL, size);
    CpuCopy(state->colors, colors, size);
    state->next = HeapAlloc(NULL, size);
    first = *colors;
    src = colors + 1;
    dst = state->next;
    n = state->count;
    for (i = 0; i < n - 1; i++)
        *dst++ = *src++;
    *dst = first;
    state->arg = arg;
    return task;
}
AT("00003944") const u8 CreateColorCycleTaskTail[2] = {0};

/**
 * @brief Blend from the colors to their rotation, then rotate and repeat.
 *
 * Each pass hands the current blend weight to the blend routine. When a
 * 255-to-0 interpolation ends, both arrays rotate left by one entry and the
 * next blend starts in the same call. The cycle runs until cancelled; a
 * cancel value of -2 also reports completion.
 */
AT("000039E0")
void ColorCycleTask(struct EngineTask *task)
{
    struct ColorCycleState *state = (struct ColorCycleState *)(task + 1);
    u8 *iwram;
    u32 contextOffset;
    u16 *colors, *colorSrc, *next, *nextSrc;
    u16 firstColor, firstNext;
    s32 i, count;

    if (task->cancel)
    {
        if (task->cancel == TASK_CANCEL_AND_COMPLETE && task->completion)
            *task->completion = -1;
        if (state->child && !state->done)
            state->child->cancel = -1;
        HeapFree(NULL, state->colors);
        HeapFree(NULL, state->next);
        FinishTask(task);
        return;
    }
restart:
    switch (task->stage)
    {
    case 0:
        state->blendFrom = COLOR_CYCLE_BLEND_START;
        state->blendTo = COLOR_CYCLE_BLEND_END;
        state->child = CreateLinearInterpolationTask(state->frames, 1, &state->blendFrom,
                                                     &state->blendTo, &state->blend,
                                                     &state->done);
        task->stage = COLOR_CYCLE_STAGE_RUN;
        /* fallthrough */
    case COLOR_CYCLE_STAGE_RUN:
        iwram = gIwramBase;
        contextOffset = ARCHIVE_RENDER_CONTEXT_OFFSET;
        sub_080807A8(*(void **)(iwram + contextOffset), state->colors, state->next,
                     state->arg, state->blend, state->count);
        if (state->done)
        {
            state->child = NULL;
            colorSrc = state->colors + 1;
            colors = state->colors;
            nextSrc = state->next + 1;
            next = state->next;
            firstColor = *colors;
            firstNext = *next;
            count = state->count;
            for (i = 0; i < count - 1; i++)
            {
                *colors++ = *colorSrc++;
                *next++ = *nextSrc++;
            }
            *colors = firstColor;
            *next = firstNext;
            task->stage = 0;
            goto restart;
        }
        break;
    }
}
