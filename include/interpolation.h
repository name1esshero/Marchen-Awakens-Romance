#ifndef INTERPOLATION_H
#define INTERPOLATION_H

#include "gba/types.h"
#include "task_manager.h"

/*
 * Payload of a LinearInterpolationTask(). Two s32 arrays of @count 16.16
 * fixed-point entries follow the header: the per-frame steps, then the
 * current values.
 */
struct LinearInterpolationState
{
    s16 frames;      /* frames left before @out is set to @to */
    s16 count;       /* halfwords in each of @from, @to and @out */
    const s16 *from;
    const s16 *to;
    s16 *out;
    s32 steps[0];
};

/* Payload of a DelayedLinearInterpolationTask(). */
struct DelayedLinearInterpolationState
{
    s16 delay;       /* frames left before the interpolation starts */
    s16 frames;
    s16 count;
    const s16 *from;
    const s16 *to;
    s16 *out;
    struct EngineTask *child;
    u32 done;        /* the child's completion flag */
};

/*
 * Move @count halfwords linearly from @from to @to over @frames frames,
 * writing each frame's values to @out; with no frames, copy @to at once
 * (still assembly at 0x08003548). @done becomes -1 when the move ends.
 */
struct EngineTask *CreateLinearInterpolationTask(s16 frames, s16 count, const s16 *from,
                                                 const s16 *to, s16 *out, u32 *done);

/*
 * As CreateLinearInterpolationTask(), but start after @delay frames, holding
 * @out at @from meanwhile (still assembly at 0x08003438).
 */
struct EngineTask *CreateDelayedLinearInterpolationTask(s16 delay, s16 frames, s16 count,
                                                        const s16 *from, const s16 *to,
                                                        s16 *out, u32 *done);

void DelayedLinearInterpolationTask(struct EngineTask *task);
void LinearInterpolationTask(struct EngineTask *task);

/*
 * Payload of a ColorCycleTask(): two halfword arrays, the second one the
 * first rotated by one entry, and a 255-to-0 blend between them.
 */
struct ColorCycleState
{
    s16 frames;      /* frames per blend */
    u16 *colors;
    u16 *next;       /* @colors rotated left by one entry */
    u32 arg;         /* passed through to the blend routine */
    s16 count;       /* entries in each array */
    s16 blendFrom;
    s16 blend;       /* current blend weight, 255 down to 0 */
    s16 blendTo;
    struct EngineTask *child;
    u32 done;        /* the blend interpolation's completion flag */
};

/*
 * Cycle @count halfwords from @colors, blending each rotation step over
 * @frames frames (zero is treated as one). @unused is never read.
 */
struct EngineTask *CreateColorCycleTask(s16 frames, const u16 *colors, u32 unused, u32 arg,
                                        s32 count, u32 *done);
void ColorCycleTask(struct EngineTask *task);

/* ScreenFadeState.mode */
#define SCREEN_FADE_IN  0   /* from the current brightness to normal */
#define SCREEN_FADE_OUT 1   /* to black, or to white with SCREEN_FADE_WHITE */

/* ScreenFadeState.color */
#define SCREEN_FADE_WHITE 1

/*
 * Payload of a ScreenFadeTask(). Entries 0-2 of each array are the three
 * brightness levels set through SpriteRuntimeSetFields8C4(); entry 3 is the
 * mosaic level, interpolated only when @mosaic is set.
 */
struct ScreenFadeState
{
    s16 frames;
    s8 mode;
    s8 color;
    s8 mosaic;
    s16 from[4];
    s16 current[4];
    s16 to[4];
    struct EngineTask *child;
    u32 done;        /* the interpolation's completion flag */
};

struct EngineTask *CreateScreenFadeTask(s32 frames, s32 mode, s32 color, s32 mosaic, u32 *done);
void ScreenFadeTask(struct EngineTask *task);

#endif /* INTERPOLATION_H */
