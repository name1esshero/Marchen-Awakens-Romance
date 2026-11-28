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

#define SCREEN_FADE_STAGE_RUN 16
#define SCREEN_FADE_LEVEL_BLACK 0
#define SCREEN_FADE_LEVEL_NORMAL 256
#define SCREEN_FADE_LEVEL_WHITE 0x1FF
#define SCREEN_FADE_MOSAIC_MAX 15

/* gIwramBase offset of a halfword packing four 4-bit mosaic sizes, the layout
 * of REG_MOSAIC; the fade writes the same level to all four. */
#define MOSAIC_SHADOW_IWRAM_OFFSET 0x082A

/* The immediate and cancel paths add this offset from a variable, and the
 * per-frame paths add it as a constant; the ROM's registers follow each. */
#define CLEAR_MOSAIC_SHADOW()                                                      do                                                                             {                                                                                  u8 *iwram_ = gIwramBase;                                                       u32 offset_ = MOSAIC_SHADOW_IWRAM_OFFSET;                                      *(u16 *)(iwram_ + offset_) = 0;                                            } while (0)

extern u8 gIwramBase[];
extern void CpuCopy(void *dest, const void *src, u32 size);
/* Blend @count entries of @from toward @to by @blend (still assembly). */
extern void sub_080807A8(void *context, u16 *from, u16 *to, u32 arg, s32 blend, s32 count);
extern void SpriteRuntimeGetFields8C4(s16 *first, s16 *second, s16 *third);
extern void SpriteRuntimeSetFields8C4(s32 first, s32 second, s32 third);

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

/**
 * @brief Fade the screen in from its current brightness, or out to black or
 * white, over @p frames frames; optionally fade the mosaic level as well.
 *
 * With no frames the end state is applied at once and @p done is set.
 * @param mode SCREEN_FADE_IN or SCREEN_FADE_OUT.
 * @param color SCREEN_FADE_WHITE to fade out to white, otherwise black.
 * @param mosaic Nonzero to fade the mosaic shadow too (15 to 0 when fading
 * in, 0 to 15 when fading out).
 */
AT("00004460")
struct EngineTask *CreateScreenFadeTask(s32 frames, s32 mode, s32 color, s32 mosaic, u32 *done)
{
    struct EngineTask *task;
    struct ScreenFadeState *state;

    if (frames == 0)
    {
        if (mode == SCREEN_FADE_OUT)
        {
            if (color == SCREEN_FADE_WHITE)
                SpriteRuntimeSetFields8C4(SCREEN_FADE_LEVEL_WHITE, SCREEN_FADE_LEVEL_WHITE,
                                          SCREEN_FADE_LEVEL_WHITE);
            else
                SpriteRuntimeSetFields8C4(SCREEN_FADE_LEVEL_BLACK, SCREEN_FADE_LEVEL_BLACK,
                                          SCREEN_FADE_LEVEL_BLACK);
            if (mosaic)
                CLEAR_MOSAIC_SHADOW();
        }
        else
        {
            SpriteRuntimeSetFields8C4(SCREEN_FADE_LEVEL_NORMAL, SCREEN_FADE_LEVEL_NORMAL,
                                      SCREEN_FADE_LEVEL_NORMAL);
        }
        if (done)
            *done = -1;
        return NULL;
    }
    task = CreateTask(&gMainTaskManager, ScreenFadeTask, 1, done, sizeof(struct ScreenFadeState));
    if (task == NULL)
        return NULL;
    state = (struct ScreenFadeState *)(task + 1);
    state->frames = frames;
    state->mode = mode;
    state->color = color;
    state->mosaic = mosaic;
    return task;
}
AT("00004460") const u8 CreateScreenFadeTaskTail[2] = {0};

/**
 * @brief Start the fade's interpolation, then apply its levels every frame.
 *
 * A cancelled fade jumps straight to its end state.
 */
AT("0000450C")
void ScreenFadeTask(struct EngineTask *task)
{
    struct ScreenFadeState *state = (struct ScreenFadeState *)(task + 1);

    if (task->cancel)
    {
        if (state->child && !state->done)
            state->child->cancel = -1;
        if (state->mode == SCREEN_FADE_OUT)
        {
            if (state->color == SCREEN_FADE_WHITE)
                SpriteRuntimeSetFields8C4(SCREEN_FADE_LEVEL_WHITE, SCREEN_FADE_LEVEL_WHITE,
                                          SCREEN_FADE_LEVEL_WHITE);
            else
                SpriteRuntimeSetFields8C4(SCREEN_FADE_LEVEL_BLACK, SCREEN_FADE_LEVEL_BLACK,
                                          SCREEN_FADE_LEVEL_BLACK);
            if (state->mosaic)
                CLEAR_MOSAIC_SHADOW();
        }
        else
        {
            SpriteRuntimeSetFields8C4(SCREEN_FADE_LEVEL_NORMAL, SCREEN_FADE_LEVEL_NORMAL,
                                      SCREEN_FADE_LEVEL_NORMAL);
        }
        FinishTask(task);
        return;
    }
    switch (task->stage)
    {
    case 0:
        if (state->mode == SCREEN_FADE_IN)
        {
            SpriteRuntimeGetFields8C4(&state->from[0], &state->from[1], &state->from[2]);
            state->to[0] = SCREEN_FADE_LEVEL_NORMAL;
            state->to[1] = SCREEN_FADE_LEVEL_NORMAL;
            state->to[2] = SCREEN_FADE_LEVEL_NORMAL;
            if (state->mosaic)
            {
                state->from[3] = SCREEN_FADE_MOSAIC_MAX;
                state->to[3] = 0;
            }
        }
        else
        {
            SpriteRuntimeGetFields8C4(&state->from[0], &state->from[1], &state->from[2]);
            if (state->color == SCREEN_FADE_WHITE)
            {
                state->to[0] = SCREEN_FADE_LEVEL_WHITE;
                state->to[1] = SCREEN_FADE_LEVEL_WHITE;
                state->to[2] = SCREEN_FADE_LEVEL_WHITE;
            }
            if (state->mosaic)
            {
                state->from[3] = 0;
                state->to[3] = SCREEN_FADE_MOSAIC_MAX;
            }
        }
        if (state->mosaic)
            state->child = CreateLinearInterpolationTask(state->frames, 4, state->from, state->to,
                                                         state->current, &state->done);
        else
            state->child = CreateLinearInterpolationTask(state->frames, 3, state->from, state->to,
                                                         state->current, &state->done);
        task->stage = SCREEN_FADE_STAGE_RUN;
        /* fallthrough */
    case SCREEN_FADE_STAGE_RUN:
        SpriteRuntimeSetFields8C4(state->current[0], state->current[1], state->current[2]);
        if (state->mosaic)
        {
            u8 *iwram = gIwramBase;
            u16 level = state->current[3];
            u32 value = (level << 12) | (level << 8) | (level << 4) | level;

            *(u16 *)(iwram + MOSAIC_SHADOW_IWRAM_OFFSET) = value;
        }
        if (state->done)
        {
            if (state->mode == SCREEN_FADE_OUT && state->mosaic)
            {
                u8 *iwram = gIwramBase;

                *(u16 *)(iwram + MOSAIC_SHADOW_IWRAM_OFFSET) = 0;
            }
            if (task->completion)
                *task->completion = -1;
            FinishTask(task);
        }
        break;
    }
}
