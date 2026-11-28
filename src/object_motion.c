/*
 * Object motion tasks: drive an object's halfword fields through the
 * interpolation task at 0x08003AE4 (CreateInterpolationTask).
 */
#include "gba/types.h"
#include "object_motion.h"
#include "task_manager.h"

#include "rom_section.h"

#define OBJECT_MOTION_FRAMES_A 32
#define OBJECT_MOTION_FRAMES_B 16
#define OBJECT_MOTION_STAGE_RUN 16

/*
 * Object motion task callbacks: on the first pass, start an interpolation
 * task that writes into the state's current value(s); on every pass, copy
 * those values into the object, and finish once the interpolation is done.
 */
#define OBJECT_PATH_TASK(address, name, mode)                                  \
AT(address) void name(struct EngineTask *task)                                 \
{                                                                              \
    struct ObjectPathTaskState *state = (struct ObjectPathTaskState *)(task + 1); \
                                                                               \
    switch (task->stage)                                                       \
    {                                                                          \
    case 0:                                                                    \
        CreateInterpolationTask(&gMainTaskManager, 0, OBJECT_MOTION_FRAMES_A,  \
                                (mode), ARRAY_COUNT(state->start),             \
                                state->start, state->end, state->current,      \
                                task->priority, 0, &state->done);              \
        task->stage = OBJECT_MOTION_STAGE_RUN;                                 \
        /* fallthrough */                                                      \
    case OBJECT_MOTION_STAGE_RUN:                                              \
        state->object->position1D4.axes.x = state->current[0];                 \
        state->object->position1D4.axes.y = state->current[1];                 \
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

OBJECT_PATH_TASK("0001B6AC", ObjectPathTaskA, INTERPOLATION_MODE_2)

/**
 * @brief Move an object's +0x1D4 pair along a path with ObjectPathTaskA().
 *
 * The object jumps to the path's start pair immediately.
 *
 * @param object Object to move.
 * @param path Start pair followed by end pair.
 * @param result Optional task completion word.
 * @return The new task.
 */
AT("0001B654")
struct EngineTask *CreateObjectPathTaskA(struct MotionObject *object,
                                         const s16 *path, u32 *result)
{
    struct EngineTask *task = CreateTask(&gMainTaskManager, ObjectPathTaskA,
                                         0, result, sizeof(struct ObjectPathTaskState));
    struct ObjectPathTaskState *state = (struct ObjectPathTaskState *)(task + 1);

    state->object = object;
    state->path = path;
    state->start[0] = object->position1D4.axes.x = path[0];
    state->start[1] = state->object->position1D4.axes.y = state->path[1];
    state->end[0] = state->path[2];
    state->end[1] = state->path[3];
    return task;
}

OBJECT_PATH_TASK("0001B77C", ObjectPathTaskB, INTERPOLATION_MODE_1)

/**
 * @brief Move an object's +0x1D4 pair from where it is to a target with
 * ObjectPathTaskB().
 * @param object Object to move.
 * @param target End pair.
 * @param result Optional task completion word.
 * @return The new task.
 */
AT("0001B72C")
struct EngineTask *CreateObjectPathTaskB(struct MotionObject *object,
                                         const s16 *target, u32 *result)
{
    struct EngineTask *task = CreateTask(&gMainTaskManager, ObjectPathTaskB,
                                         0, result, sizeof(struct ObjectPathTaskState));
    struct ObjectPathTaskState *state = (struct ObjectPathTaskState *)(task + 1);

    state->object = object;
    state->path = target;
    state->start[0] = object->position1D4.axes.x;
    state->start[1] = state->object->position1D4.axes.y;
    state->end[0] = target[0];
    state->end[1] = target[1];
    return task;
}

OBJECT_MOTION_TASK("0001B83C", ObjectMotionTaskA, OBJECT_MOTION_FRAMES_A,
                   INTERPOLATION_MODE_2, field1A)
OBJECT_MOTION_TASK("0001B8EC", ObjectMotionTaskB, OBJECT_MOTION_FRAMES_B,
                   INTERPOLATION_MODE_0, field2E)

/** Create the first object-motion task and initialize its vertical movement. */
AT("0001B7FC")
struct EngineTask *CreateObjectMotionTaskA(struct MotionObject *object, u32 *result)
{
    struct EngineTask *task = CreateTask(&gMainTaskManager, ObjectMotionTaskA, 0,
                                         result, sizeof(struct ObjectMotionTaskState));
    struct ObjectMotionTaskState *state = (struct ObjectMotionTaskState *)(task + 1);

    state->object = object;
    object->field18 = 120;
    object->field1A = -32;
    state->value04 = -32;
    state->value08 = 24;
    return task;
}

/** Create the second object-motion task and enable motion flag 2. */
AT("0001B8AC")
struct EngineTask *CreateObjectMotionTaskB(struct MotionObject *object, u32 *result)
{
    struct EngineTask *task = CreateTask(&gMainTaskManager, ObjectMotionTaskB, 0,
                                         result, sizeof(struct ObjectMotionTaskState));
    struct ObjectMotionTaskState *state = (struct ObjectMotionTaskState *)(task + 1);

    state->object = object;
    ((u8 *)object)[MOTION_OBJECT_FLAGS_OFFSET] |= MOTION_OBJECT_FLAG_2;
    state->value04 = 256;
    state->value08 = 0;
    return task;
}
