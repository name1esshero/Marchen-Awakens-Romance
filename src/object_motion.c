/*
 * Object motion tasks: drive an object's halfword fields through the
 * interpolation task at 0x08003AE4 (CreateInterpolationTask).
 *
 * The same four constructor/callback pairs exist twice: once for the
 * object's +0x1D4 position pair with 32-frame paths, and once for its
 * +0x312 pair with 16-frame paths.
 */
#include "gba/types.h"
#include "game_state.h"
#include "object_motion.h"
#include "runtime_objects.h"
#include "runtime_state.h"
#include "task_manager.h"

#include "rom_section.h"

#define OBJECT_MOTION_STAGE_RUN 16
#define OBJECT_MOTION_A_START_18 120
#define OBJECT_MOTION_A_FROM (-32)
#define OBJECT_MOTION_A_TO 24
#define OBJECT_MOTION_B_FROM 256
#define OBJECT_MOTION_B_TO 0

/*
 * Callbacks: on the first pass, start an interpolation task that writes into
 * the state's current value(s); on every pass, copy those values into the
 * object, and finish once the interpolation reports done.
 */
#define OBJECT_PATH_TASK(address, name, position, frames, mode)                \
AT(address) void name(struct EngineTask *task)                                 \
{                                                                              \
    struct ObjectPathTaskState *state = (struct ObjectPathTaskState *)(task + 1); \
                                                                               \
    switch (task->stage)                                                       \
    {                                                                          \
    case 0:                                                                    \
        CreateInterpolationTask(&gMainTaskManager, 0, (frames), (mode),        \
                                ARRAY_COUNT(state->start), state->start,       \
                                state->end, state->current, task->priority, 0, \
                                &state->done);                                 \
        task->stage = OBJECT_MOTION_STAGE_RUN;                                 \
        /* fallthrough */                                                      \
    case OBJECT_MOTION_STAGE_RUN:                                              \
        state->object->position.axes.x = state->current[0];                    \
        state->object->position.axes.y = state->current[1];                    \
        if (state->done)                                                       \
        {                                                                      \
            if (task->completion)                                              \
                *task->completion = -1;                                        \
            FinishTask(task);                                                  \
        }                                                                      \
        break;                                                                 \
    }                                                                          \
}

#define OBJECT_MOTION_TASK(address, name, frames, mode, field)                 \
AT(address) void name(struct EngineTask *task)                                 \
{                                                                              \
    struct ObjectMotionTaskState *state =                                      \
        (struct ObjectMotionTaskState *)(task + 1);                            \
                                                                               \
    switch (task->stage)                                                       \
    {                                                                          \
    case 0:                                                                    \
        CreateInterpolationTask(&gMainTaskManager, 0, (frames), (mode), 1,     \
                                &state->value04, &state->value08,              \
                                &state->current06, task->priority, 0,          \
                                &state->done);                                 \
        task->stage = OBJECT_MOTION_STAGE_RUN;                                 \
        /* fallthrough */                                                      \
    case OBJECT_MOTION_STAGE_RUN:                                              \
        state->object->field = state->current06;                               \
        if (state->done)                                                       \
        {                                                                      \
            if (task->completion)                                              \
                *task->completion = -1;                                        \
            FinishTask(task);                                                  \
        }                                                                      \
        break;                                                                 \
    }                                                                          \
}

/* Move a position pair along a path: jump to its start pair, then
 * interpolate to its end pair. */
#define CREATE_OBJECT_PATH_TASK(address, name, callback, position)             \
AT(address)                                                                    \
struct EngineTask *name(struct MotionObject *object, const s16 *path,          \
                        u32 *result)                                           \
{                                                                              \
    struct EngineTask *task = CreateTask(&gMainTaskManager, (callback), 0,     \
                                         result, sizeof(struct ObjectPathTaskState)); \
    struct ObjectPathTaskState *state = (struct ObjectPathTaskState *)(task + 1); \
                                                                               \
    state->object = object;                                                    \
    state->path = path;                                                        \
    state->start[0] = object->position.axes.x = path[0];                       \
    state->start[1] = state->object->position.axes.y = state->path[1];         \
    state->end[0] = state->path[2];                                            \
    state->end[1] = state->path[3];                                            \
    return task;                                                               \
}

/* Move a position pair from where it is to a target pair. */
#define CREATE_OBJECT_TARGET_TASK(address, name, callback, position)           \
AT(address)                                                                    \
struct EngineTask *name(struct MotionObject *object, const s16 *target,        \
                        u32 *result)                                           \
{                                                                              \
    struct EngineTask *task = CreateTask(&gMainTaskManager, (callback), 0,     \
                                         result, sizeof(struct ObjectPathTaskState)); \
    struct ObjectPathTaskState *state = (struct ObjectPathTaskState *)(task + 1); \
                                                                               \
    state->object = object;                                                    \
    state->path = target;                                                      \
    state->start[0] = object->position.axes.x;                                 \
    state->start[1] = state->object->position.axes.y;                          \
    state->end[0] = target[0];                                                 \
    state->end[1] = target[1];                                                 \
    return task;                                                               \
}

/* Set field18/field1A and interpolate field1A from -32 to 24. */
#define CREATE_OBJECT_MOTION_TASK_A(address, name, callback)                   \
AT(address)                                                                    \
struct EngineTask *name(struct MotionObject *object, u32 *result)              \
{                                                                              \
    struct EngineTask *task = CreateTask(&gMainTaskManager, (callback), 0,     \
                                         result, sizeof(struct ObjectMotionTaskState)); \
    struct ObjectMotionTaskState *state = (struct ObjectMotionTaskState *)(task + 1); \
                                                                               \
    state->object = object;                                                    \
    object->field18 = OBJECT_MOTION_A_START_18;                                \
    object->field1A = OBJECT_MOTION_A_FROM;                                    \
    state->value04 = OBJECT_MOTION_A_FROM;                                     \
    state->value08 = OBJECT_MOTION_A_TO;                                       \
    return task;                                                               \
}

/* Set motion flag 2 and interpolate field2E from 256 to 0. */
#define CREATE_OBJECT_MOTION_TASK_B(address, name, callback)                   \
AT(address)                                                                    \
struct EngineTask *name(struct MotionObject *object, u32 *result)              \
{                                                                              \
    struct EngineTask *task = CreateTask(&gMainTaskManager, (callback), 0,     \
                                         result, sizeof(struct ObjectMotionTaskState)); \
    struct ObjectMotionTaskState *state = (struct ObjectMotionTaskState *)(task + 1); \
                                                                               \
    state->object = object;                                                    \
    ((u8 *)object)[MOTION_OBJECT_FLAGS_OFFSET] |= MOTION_OBJECT_FLAG_2;        \
    state->value04 = OBJECT_MOTION_B_FROM;                                     \
    state->value08 = OBJECT_MOTION_B_TO;                                       \
    return task;                                                               \
}

/* +0x1D4 family */
CREATE_OBJECT_PATH_TASK("0001B654", CreateObjectPathTaskA, ObjectPathTaskA, position1D4)
OBJECT_PATH_TASK("0001B6AC", ObjectPathTaskA, position1D4, 32, INTERPOLATION_MODE_2)
CREATE_OBJECT_TARGET_TASK("0001B72C", CreateObjectPathTaskB, ObjectPathTaskB, position1D4)
OBJECT_PATH_TASK("0001B77C", ObjectPathTaskB, position1D4, 32, INTERPOLATION_MODE_1)
CREATE_OBJECT_MOTION_TASK_A("0001B7FC", CreateObjectMotionTaskA, ObjectMotionTaskA)
OBJECT_MOTION_TASK("0001B83C", ObjectMotionTaskA, 32, INTERPOLATION_MODE_2, field1A)
CREATE_OBJECT_MOTION_TASK_B("0001B8AC", CreateObjectMotionTaskB, ObjectMotionTaskB)
OBJECT_MOTION_TASK("0001B8EC", ObjectMotionTaskB, 16, INTERPOLATION_MODE_0, field2E)

/* +0x312 family */
CREATE_OBJECT_PATH_TASK("0001D930", CreateObjectPathTaskC, ObjectPathTaskC, block310)
OBJECT_PATH_TASK("0001D98C", ObjectPathTaskC, block310, 16, INTERPOLATION_MODE_2)
CREATE_OBJECT_TARGET_TASK("0001DA0C", CreateObjectPathTaskD, ObjectPathTaskD, block310)
OBJECT_PATH_TASK("0001DA5C", ObjectPathTaskD, block310, 16, INTERPOLATION_MODE_1)
CREATE_OBJECT_MOTION_TASK_A("0001DADC", CreateObjectMotionTaskC, ObjectMotionTaskC)
OBJECT_MOTION_TASK("0001DB1C", ObjectMotionTaskC, 16, INTERPOLATION_MODE_2, field1A)
CREATE_OBJECT_MOTION_TASK_B("0001DB8C", CreateObjectMotionTaskD, ObjectMotionTaskD)
OBJECT_MOTION_TASK("0001DBCC", ObjectMotionTaskD, 16, INTERPOLATION_MODE_0, field2E)

/* Each object group's task manager sits at gSecondaryRuntime + group * 32. */
#define GROUP_TASK_MANAGER(group) \
    ((struct TaskManager *)(gSecondaryRuntime + (group) * 32))
#define OBJECT_MOVE_TO_TARGET_FRAMES 64

/* Payload of an ObjectMoveToTargetTask(). */
struct ObjectMoveTaskState
{
    s8 group;
    s8 slot;
    s16 from[2];
    s16 current[2];
    s16 to[2];
    u32 done;
};

/** Create an ObjectMoveToTargetTask() on the object group's task manager.
 * Nothing in the ROM calls it. @p unused is never read. */
AT("00016460")
struct EngineTask *CreateObjectMoveToTargetTask(u32 group, u32 slot, u32 unused, u32 *completion)
{
    struct EngineTask *task = CreateTask(GROUP_TASK_MANAGER(group), ObjectMoveToTargetTask, 0,
                                         completion, sizeof(struct ObjectMoveTaskState));
    struct ObjectMoveTaskState *state = (struct ObjectMoveTaskState *)(task + 1);

    state->group = group;
    state->slot = slot;
    return task;
}

/**
 * @brief Move an object's coordinates to the game-state target point.
 *
 * Interpolates from the object's current integer coordinates to the integer
 * halves of game state +0x424C/+0x4250 over 64 frames.
 */
AT("00016494")
void ObjectMoveToTargetTask(struct EngineTask *task)
{
    struct ObjectMoveTaskState *state = (struct ObjectMoveTaskState *)(task + 1);

    switch (task->stage)
    {
    case 0:
        state->from[0] = RuntimeObjectGetField1A(state->group, state->slot);
        state->from[1] = RuntimeObjectGetField1E(state->group, state->slot);
        state->to[0] = (s32)GameStateGetField424C() >> 16;
        state->to[1] = (s32)GameStateGetField4250() >> 16;
        CreateInterpolationTask(GROUP_TASK_MANAGER(state->group), 0, OBJECT_MOVE_TO_TARGET_FRAMES,
                                INTERPOLATION_MODE_0, ARRAY_COUNT(state->from), state->from,
                                state->to, state->current, task->priority, 0, &state->done);
        task->stage = OBJECT_MOTION_STAGE_RUN;
        /* fallthrough */
    case OBJECT_MOTION_STAGE_RUN:
        RuntimeObjectSetFixed18(state->group, state->slot, state->current[0]);
        RuntimeObjectSetFixed1C(state->group, state->slot, state->current[1]);
        if (state->done)
        {
            if (task->completion)
                *task->completion = -1;
            FinishTask(task);
        }
        break;
    }
}
