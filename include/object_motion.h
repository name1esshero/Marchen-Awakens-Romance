#ifndef OBJECT_MOTION_H
#define OBJECT_MOTION_H

#include "gba/types.h"
#include "task_manager.h"

/*
 * The halfword pairs at +0x1D4 and +0x312 are accessed through unions: the ROM reloads
 * the object pointer after each store to it, which agbcc does only when the
 * store's type may alias the pointer (see docs/AGBCC_CODEGEN.md).
 */
union MotionObjectPosition
{
    struct
    {
        s16 x;
        s16 y;
    } axes;
    s16 coords[2];
};

/* +0x310: a halfword whose meaning is unknown, then the second position
 * pair. The ABI aligns aggregates to four bytes, so the union starts at
 * +0x310 rather than at the pair itself. */
union MotionObjectPosition310
{
    struct
    {
        s16 unknown310;
        s16 x;
        s16 y;
    } axes;
    s16 halfwords[3];
};

struct MotionObject
{
    u8 unknown00[24];
    s16 field18;
    s16 field1A;
    u8 unknown1C[11];
    u8 flags27;
    u8 unknown28[6];
    s16 field2E;
    u8 unknown30[0x1D4 - 0x30];
    union MotionObjectPosition position1D4;
    u8 unknown1D8[0x310 - 0x1D8];
    union MotionObjectPosition310 block310;
};

/* One value interpolated from value04 to value08 through current06. */
struct ObjectMotionTaskState
{
    struct MotionObject *object;
    s16 value04;
    s16 current06;
    s16 value08;
    u32 done;               /* set by the interpolation task */
};

/* The +0x1D4 pair interpolated from start to end through current. */
struct ObjectPathTaskState
{
    struct MotionObject *object;
    const s16 *path;        /* start pair, then end pair */
    s16 start[2];
    s16 current[2];
    s16 end[2];
    u32 done;
};


/* Byte offset and bit of the motion flags in MotionObject.flags27. */
enum
{
    MOTION_OBJECT_FLAGS_OFFSET = 39,
    MOTION_OBJECT_FLAG_2 = 1 << 2
};

/* Interpolation modes for CreateInterpolationTask(): linear and four easing
 * curves (see "sub_08003AE4/sub_08003E94" in docs/decompilation-notes.md). */
enum
{
    INTERPOLATION_MODE_0,
    INTERPOLATION_MODE_1,
    INTERPOLATION_MODE_2,
    INTERPOLATION_MODE_3,
    INTERPOLATION_MODE_4,
};

/*
 * Interpolate @count halfwords from @from to @to into @out over @frames
 * frames (still assembly at 0x08003AE4). With no delay and no frames it
 * copies @to immediately. @done becomes nonzero when the interpolation ends.
 */
struct EngineTask *CreateInterpolationTask(struct TaskManager *manager, s32 delay,
                                           s32 frames, s32 mode, s32 count,
                                           const s16 *from, const s16 *to, s16 *out,
                                           u32 queue, s32 unknown, u32 *done);

void ObjectPathTaskA(struct EngineTask *task);
void ObjectPathTaskB(struct EngineTask *task);
void ObjectMotionTaskA(struct EngineTask *task);
void ObjectMotionTaskB(struct EngineTask *task);
struct EngineTask *CreateObjectPathTaskA(struct MotionObject *object,
                                         const s16 *path, u32 *result);
struct EngineTask *CreateObjectPathTaskB(struct MotionObject *object,
                                         const s16 *target, u32 *result);
struct EngineTask *CreateObjectMotionTaskA(struct MotionObject *object, u32 *result);
struct EngineTask *CreateObjectMotionTaskB(struct MotionObject *object, u32 *result);
void ObjectPathTaskC(struct EngineTask *task);
void ObjectPathTaskD(struct EngineTask *task);
void ObjectMotionTaskC(struct EngineTask *task);
void ObjectMotionTaskD(struct EngineTask *task);
struct EngineTask *CreateObjectPathTaskC(struct MotionObject *object,
                                         const s16 *path, u32 *result);
struct EngineTask *CreateObjectPathTaskD(struct MotionObject *object,
                                         const s16 *target, u32 *result);
struct EngineTask *CreateObjectMotionTaskC(struct MotionObject *object, u32 *result);
struct EngineTask *CreateObjectMotionTaskD(struct MotionObject *object, u32 *result);

struct EngineTask *CreateObjectMoveToTargetTask(u32 group, u32 slot, u32 unused, u32 *completion);
void ObjectMoveToTargetTask(struct EngineTask *task);

#endif /* OBJECT_MOTION_H */
