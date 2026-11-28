/* Small task constructors recovered from the engine front ends. Task headers
 * are 32 bytes; state offsets below are therefore expressed from the returned
 * allocation exactly as the callbacks consume them.
 */
#include "gba/types.h"

#include "dialogue.h"
#include "bitset.h"
#include "input.h"
#include "heap.h"
#include "runtime_accessors.h"
#include "runtime_leaf.h"
#include "runtime_misc.h"
#include "runtime_state.h"
#include "rom_section.h"
#include "task_constructors.h"

#define SPRITE_RESET_MANAGER_OFFSET 64
#define SPRITE_RESET_TASK_SIZE 8
#define SPRITE_RESET_TASK_SPRITE_OFFSET 32
#define SPRITE_RESET_TASK_MODE_OFFSET 36

#define MAP_GENERATION_TASK_SIZE 308
#define MAP_GENERATION_TASK_PAYLOAD_OFFSET 32
#define MAP_GENERATION_TASK_STATE_OFFSET 28
#define MAP_GENERATION_TASK_FIELD644_OFFSET 32
#define MAP_GENERATION_TASK_CELL_OFFSET 36
#define MAP_GENERATION_TASK_ARG5_OFFSET 40
#define MAP_GENERATION_TASK_ARG6_OFFSET 44
#define MAP_GENERATION_TASK_MODE_OFFSET 336

extern const char gBattleNamedTaskAResourceName[];
extern const char gBattleNamedTaskBResourceName[];
extern const char gResource77A03[];
extern const char gResourceSpBa04[];
extern const char gResourceTestE02[];
extern u8 *CreateTask(void *manager, void *callback, u32 priority,
                      s32 *result, u32 stateSize);
extern u8 gMainTaskManager;
extern u8 gAuxTaskManager;
extern void ScriptAddPendingTasks(s32 count);
extern void CpuFill(void *destination, u32 size, u32 value);
extern char *strcpy(char *, const char *);
extern void sub_0805615C(void);
extern void RuntimeSetFlagC0(u32, s32);
extern s32 SpriteResourceFindGroup(s32, const char *);
extern void VramFillTask(void *task);
extern void ScriptSpriteResetTask(void *task);
extern void ScriptSpriteResetAllTask(void *task);
extern void sub_08006228(void *task);
extern struct EngineTask *CreateTask6C8F0(u32 *completion);
extern u32 GameStateGetField4240(void);
extern void GameStateSetField4240(u32 value);
extern void sub_0800E7EC(void *task);
extern void sub_08025754(void *task);
extern void sub_080261A4(void *task);
extern void sub_0802761C(void *task);
extern void sub_080278F4(void *task);
extern void sub_0802A118(void *task);
extern void sub_08030218(void *task);
extern void sub_08007178(void *task);
extern void sub_08007410(void *task);
extern void sub_08076C5C(void *task);
extern void sub_08077584(void *task);
static void FieldObjectReleaseTask(void *rawTask);
extern void sub_0800E6D8(void *task);
extern void sub_0800ED5C(void *task);
extern void sub_0800DD6C(void *task);
extern void sub_0800E1BC(void *task);
extern void sub_0800EA10(void *task);
extern void sub_0800F350(void *task);
extern void sub_0800F6AC(void *task);
extern void sub_0801001C(void *task);
extern void EffectSlotReleaseTask(void *task);
extern void sub_08065EB4(void *task);
extern void sub_08069E00(void *task);
extern void sub_0806F018(void *task);
extern void sub_0806F664(void *task);

extern void sub_0806FAC4(void *task);
extern void sub_080710BC(void *task);
extern void ScriptCompletePendingTasks(u32 count);
extern void FinishTask(void *task);
extern void *CreateFieldEventTask(s16 first, s16 second, s16 third,
    s16 fourth, s16 value, void *objectData, u32 *completion);

struct MapCoordinateTaskData
{
    s16 mode;
    s16 result;
    s16 coordinate;
    u16 unused06;
    u32 eventCompletion;
};

struct InputWaitTask
{
    u8 unknown00[24];
    s32 *completion;
    u8 unknown1C[4];
    s16 inputSlot;
    u16 keyMask;
};

/* One of the 44-byte field-object records at game state +0x610. */
struct FieldObjectRecord
{
    u8 active:1;
    u8 flags1:4;
    u8 visibility:2;
    u8 flags7:1;
    u8 unknown01[19];
    u16 scaleX;             /* 8.8 fixed point */
    u16 scaleY;
    u8 unknown18[2];
    u16 busyBits;           /* tasks still animating the object */
    u8 unknown1C[12];
    void *sprite;           /* released with SpriteAuxiliaryReset() */
};

#define FIELD_OBJECT_SCALE_ONE 0x100
#define FIELD_OBJECT_VISIBILITY_DEFAULT 3
#define BUSY_WAIT_TASK_STATE_SIZE 12
#define FIELD_OBJECT_BUSY_BITS_OFFSET 0x1A
#define RECORD_1190_BUSY_BITS_OFFSET 0x12
#define RECORD_0B90_BUSY_BITS_OFFSET 0x1A

struct TimedInputWaitData
{
    s32 framesLeft;
    s16 inputSlot;
    u16 keyMask;
};

struct TimedInputWaitTask
{
    u8 unknown00[24];
    s32 *completion;
    u8 unknown1C[4];
    struct TimedInputWaitData data;
};

/* Payload of a busy-wait task: the watched record, the bits of its busy
 * halfword to wait on (or BUSY_WAIT_ANY_BIT), and an optional busy flag. */
struct BusyWaitState
{
    u32 index;
    s32 mask;
    u32 *busy;
};

struct BusyWaitTask
{
    u8 unknown00[24];
    s32 *completion;
    u8 unknown1C[4];
    struct BusyWaitState state;
};

#define BUSY_WAIT_ANY_BIT (-1)

struct BitWaitTask
{
    u8 unknown00[24];
    s32 *completion;
    u8 unknown1C[4];
    u32 bit;
    const u8 *bits;
};

#define TIMED_INPUT_WAIT_FAILED 0x7FFF

struct MapCoordinateTask
{
    u8 unknown00[14];
    u16 stage;
    u8 unknown10[8];
    s32 *completion;
    u8 unknown1C[4];
    struct MapCoordinateTaskData data;
};

/* Payload of the main scene task. @result is the completion word of
 * whichever child task the scene is waiting on. */
struct SceneTaskData
{
    u8 unknown00[72];
    u32 result;
    u8 unknown4C[8];
    s16 mode;            /* scene mode chosen by the selection task */
    u8 unknown56[2];
};

struct SceneTask
{
    u8 unknown00[14];
    u16 stage;
    u8 unknown10[16];
    struct SceneTaskData data;
};

enum
{
    SCENE_STAGE_INIT = 0,
    SCENE_STAGE_SELECT = 16,
    SCENE_STAGE_WAIT_SELECT = 32,
    SCENE_STAGE_RUN_MODE = 0x1010,
    SCENE_STAGE_WAIT_MODE = 0x1020,
};

/* State owned by the field-effect task created at 0x08077370. The unknown
 * spans are retained until its callback is decompiled; the known members are
 * named from the constructor's writes and resource lookups. */
struct BattleSpriteEffectTaskState
{
    u8 unknown00[84];
    u32 value54;
    s32 owner;
    u32 value5C;
    s32 resourceGroup60;
    s32 resourceGroup64;
    s32 x;
    s32 y;
    u8 unknown70[52];
    u32 valueA4;
};

struct LargeBattleSpriteEffectTaskState
{
    u8 unknown00[84];
    u32 value54;
    s32 owner;
    u32 value5C;
    s32 resourceGroup60;
    s32 resourceGroup64;
    s32 x;
    s32 y;
    u8 unknown70[712];
};

/* Known fields of two battle tasks whose callbacks still own the preceding
 * state. Offsets are from the complete EngineTask allocation. */
struct BattleNamedTaskA
{
    u8 unknown00[104];
    u8 owner;
    u8 isPrimary;
    u8 slot;
    u8 reset;
    u8 unknown108[4];
    u16 resourceGroup;
};

struct BattleNamedTaskB
{
    u8 unknown00[251];
    u8 owner;
    u8 isPrimary;
    u8 slot;
    u8 reset;
    u8 unknown255[3];
    u16 resourceGroup;
};


enum
{
    MAP_COORDINATE_MODE_0,
    MAP_COORDINATE_MODE_1,
    MAP_COORDINATE_MODE_2,
    MAP_COORDINATE_MODE_3,
    MAP_COORDINATE_MODE_4,
    MAP_FIELD_EVENT_X = 204,
    MAP_FIELD_EVENT_Y = 92
};

enum
{
    NAMED_RUNTIME_RECORD_TASK_STATE_SIZE = 32,
    NAMED_RUNTIME_RECORD_TASK_NAME_OFFSET = 36
};

enum
{
    RUNTIME_TASK_69DB4_PAYLOAD_SIZE = 0x7038,
    RUNTIME_TASK_69DB4_OWNER_STATE_OFFSET = 20,
    RUNTIME_TASK_69DB4_OWNER_NEXT_STATE = 20,
    RUNTIME_TASK_69DB4_OWNER_SLOT = 0x11CC,
    RUNTIME_TASK_69DB4_TARGET_SLOT = 0x11D0,
    RUNTIME_TASK_69DB4_OWNER_TARGET = 0xA90
};

/* The constructor accepts a parent scene-work block and creates a child task.
 * Both allocations are accessed through this partial union so the parent
 * state write may alias the child task's stored parent pointer. This matches
 * the ROM's required reload without volatile access or compiler hints. */
union RuntimeTask69DB4State
{
    struct
    {
        u8 unknown0000[RUNTIME_TASK_69DB4_OWNER_STATE_OFFSET];
        u16 state;
    } owner;
    struct
    {
        u8 unknown0000[RUNTIME_TASK_69DB4_OWNER_SLOT];
        union RuntimeTask69DB4State *owner;
        u8 *target;
    } child;
};

static void SceneTask(void *rawTask);
static void FieldObjectBusyWaitTask(void *rawTask);
static void Record1190BusyWaitTask(void *rawTask);
static void Record0B90BusyWaitTask(void *rawTask);
static void MapCoordinateTask(void *rawTask);
static void InputWaitTask(void *rawTask);
static void TimedInputWaitTask(void *rawTask);
static void BitWaitTask(void *rawTask);

/** Schedule an asynchronous VRAM fill on the aux task manager.
 * @param destination VRAM address to fill.
 * @param size Number of bytes to fill.
 * @param value Fill value.
 * @return Nothing. */
AT("000037D8") void ScheduleVramFillTask(void *destination, u32 size, u32 value)
{
    u8 *task = CreateTask(&gAuxTaskManager, (void *)((u32)VramFillTask + 1),
                          0, 0, 12);
    u8 *state = task + 32;
    *(void **)(task + 32) = destination;
    *(u32 *)(state + 4) = size;
    *(u32 *)(state + 8) = value;
}

/** Schedule a task that waits for the given keys, marking one script wait
 * pending if the task is created.
 * @param inputSlot Key-input state slot to inspect.
 * @param keyMask Keys to consume from the slot's pressed state.
 * @param result Optional task completion word.
 * @return Always 0x7fff, regardless of whether the task was created. */
AT("00005378") s32 CreateInputWaitTask(s32 inputSlot, s32 keyMask,
                                        s32 *result)
{
    u8 *task = CreateTask(&gMainTaskManager, InputWaitTask,
                          0, result, 4);
    if (task != 0) {
        *(u16 *)(task + 32) = inputSlot;
        *(u16 *)(task + 34) = keyMask;
        ScriptAddPendingTasks(1);
    }
    return 0x7fff;
}

/** Wait until a requested key is pressed, then complete the script wait and
 * release the task. */
AT("000053B4") static void InputWaitTask(void *rawTask)
{
    struct InputWaitTask *task = rawTask;

    if (KeyInputConsumePressed(task->keyMask, task->inputSlot))
    {
        ScriptCompletePendingTasks(1);
        if (task->completion != 0)
            *task->completion = -1;
        FinishTask(rawTask);
    }
}

/**
 * @brief Schedule a key wait that also ends after a frame limit.
 * @param frames Frames to wait; zero marks the result complete immediately.
 * @param inputSlot Key-input state slot to inspect.
 * @param keyMask Keys that end the wait early.
 * @param result Optional task completion word.
 * @return 1, or 0x7FFF when the task cannot be created.
 */
AT("000053E4") s32 CreateTimedInputWaitTask(s32 frames, s32 inputSlot,
                                             s32 keyMask, s32 *result)
{
    u8 *task;
    u8 *state;

    if (RuntimeReturnArgument(frames) == 0)
    {
        if (result != 0)
            *result = -1;
        goto done;
    }
    task = CreateTask(&gMainTaskManager, TimedInputWaitTask, 0, result,
                      sizeof(struct TimedInputWaitData));
    if (task == 0)
        goto failed;
    state = task + 32;
    *(s32 *)(task + 32) = RuntimeReturnArgument(frames);
    *(u16 *)(state + 4) = inputSlot;
    *(u16 *)(state + 6) = keyMask;
    ScriptAddPendingTasks(1);
done:
    return 1;
failed:
    return TIMED_INPUT_WAIT_FAILED;
}

/** Count down, and complete the script wait when time runs out or one of
 * the requested keys is pressed. */
AT("00005458") static void TimedInputWaitTask(void *rawTask)
{
    struct TimedInputWaitTask *task = rawTask;
    struct TimedInputWaitData *data = &task->data;

    if (--task->data.framesLeft < 0
     || KeyInputConsumePressed(data->keyMask, data->inputSlot))
    {
        ScriptCompletePendingTasks(1);
        if (task->completion != 0)
            *task->completion = -1;
        FinishTask(rawTask);
    }
}
AT("00005458") const u8 TimedInputWaitTaskTail[2] = {0, 0};

/**
 * @brief Report a bit and, if requested, wait for the script until it clears.
 * @param bit Bit index in @p bits.
 * @param bits Bitset to test.
 * @param out Receives the bit's state (zero when clear).
 * @param wait Nonzero to create a task that waits while the bit is set.
 * @param result Optional task completion word.
 */
AT("00005498") void StartBitWait(u32 bit, const u8 *bits, s32 *out, s32 wait,
                                  s32 *result)
{
    void (*callback)(void *);
    struct BitWaitTask *task;

    *out = *(const s8 *)bits;
    if (BitTest(bits, bit) == 0)
    {
        *out = 0;
        return;
    }
    if (wait == 0)
    {
        *out = BitTest(bits, bit);
        return;
    }
    task = (struct BitWaitTask *)CreateTask(&gMainTaskManager,
                                            callback = BitWaitTask, 0, result,
                                            sizeof(u32) + sizeof(const u8 *));
    task->bits = bits;
    task->bit = bit;
    ScriptAddPendingTasks(1);
    callback(task);
}

/** Complete the script wait once the watched bit clears. */
AT("00005500") static void BitWaitTask(void *rawTask)
{
    struct BitWaitTask *task = rawTask;

    if (BitTest(task->bits, task->bit) == 0)
    {
        ScriptCompletePendingTasks(1);
        if (task->completion != 0)
            *task->completion = -1;
        FinishTask(rawTask);
    }
}
AT("00005500") const u8 BitWaitTaskTail[2] = {0, 0};

/**
 * @brief Create a large scene child task and bind it to its parent work block.
 * @param owner Parent scene-work block. Its state changes to 20.
 * @param completion Optional completion word owned by the task system.
 * @return The newly allocated child task.
 */
AT("00069DB4")
u8 *CreateRuntimeTask69DB4(union RuntimeTask69DB4State *owner,
                           s32 *completion)
{
    union RuntimeTask69DB4State *task =
        (union RuntimeTask69DB4State *)CreateTask(
            &gMainTaskManager, sub_08069E00, 0, completion,
            RUNTIME_TASK_69DB4_PAYLOAD_SIZE);

    task->child.owner = owner;
    owner->owner.state = RUNTIME_TASK_69DB4_OWNER_NEXT_STATE;
    task->child.target = (u8 *)task->child.owner
        + RUNTIME_TASK_69DB4_OWNER_TARGET;
    return (u8 *)task;
}

/** Create the main scene task.
 * @param result Optional task completion word.
 * @return The new task, or NULL if creation fails. */
AT("00006050") u8 *CreateSceneTask(s32 *result)
{
    u8 *task = CreateTask(&gMainTaskManager, SceneTask,
                          1, result, sizeof(struct SceneTaskData));
    if (task == 0)
        return 0;
    return task;
}

/**
 * @brief Run the scene loop: reset the display state, then alternate between
 * the scene selection task and the scene-mode task it picks.
 *
 * Every pass also advances the game-state frame counter at +0x4240.
 */
AT("00006078") static void SceneTask(void *rawTask)
{
    struct SceneTask *task = rawTask;
    struct SceneTaskData *data = &task->data;

    switch (task->stage)
    {
    case SCENE_STAGE_INIT:
        GameStateSetField12EE(-1);
        IwramSetFlags0810(0, 0);
        IwramSetFlags0810(1, 0);
        IwramSetFlags0810(2, 0);
        IwramSetFlags0810(3, 0);
        task->stage = SCENE_STAGE_SELECT;
        break;
    case SCENE_STAGE_SELECT:
        CreateTask6C8F0(&data->result);
        task->stage = SCENE_STAGE_WAIT_SELECT;
        break;
    case SCENE_STAGE_WAIT_SELECT:
        if (data->result)
        {
            data->mode = data->result;
            task->stage = SCENE_STAGE_RUN_MODE;
        }
        break;
    case SCENE_STAGE_RUN_MODE:
        if (data->result)
        {
            CreateSceneModeTask(data->mode, (s32 *)&data->result);
            task->stage = SCENE_STAGE_WAIT_MODE;
        }
        break;
    case SCENE_STAGE_WAIT_MODE:
        if (data->result)
            task->stage = SCENE_STAGE_SELECT;
        break;
    }
    GameStateSetField4240(GameStateGetField4240() + 1);
}
AT("00006078") const u8 SceneTaskTail[2] = {0};

/**
 * @brief Create the runtime task handled by sub_08007410 and copy its name.
 * @param resourceName Name stored at the start of the task-specific payload.
 * @param completion Optional completion word owned by the task system.
 * @return The newly allocated task.
 */
AT("000073DC") u8 *CreateNamedRuntimeRecordTask(const char *resourceName,
                                                 s32 *completion)
{
    u8 *task = CreateTask(&gMainTaskManager, sub_08007410, 0, completion,
                          NAMED_RUNTIME_RECORD_TASK_STATE_SIZE);

    strcpy((char *)task + NAMED_RUNTIME_RECORD_TASK_NAME_OFFSET, resourceName);
    return task;
}

/**
 * @brief Create a field-event mode task.
 * @param mode Signed 16-bit mode stored in the task state.
 * @param completion Optional completion word owned by the task system.
 * @return The newly allocated task.
 */
AT("00065E88") u8 *CreateFieldEventModeTask(s16 mode, s32 *completion)
{
    u8 *task;
    s32 signedMode = mode;

    task = CreateTask(&gMainTaskManager, sub_08065EB4, 0, completion, 32);
    *(u16 *)(task + 52) = signedMode;
    return task;
}

/**
 * Create the field-effect task that uses the 77A03 and SP_BA04 sprite groups.
 * Positions arrive as 16.16 fixed-point values and are stored as pixels.
 */
AT("00077370") u8 *CreateBattleSpriteEffectTask(s32 *completion, u32 value54,
    s32 owner, u32 value5C, s32 x, s32 y, u32 valueA4)
{
    u8 *task = CreateTask(gSecondaryRuntime + owner * 32,
                          sub_08076C5C, 0, completion,
                          sizeof(struct BattleSpriteEffectTaskState));
    struct BattleSpriteEffectTaskState *state = (void *)(task + 32);

    state->value54 = value54;
    state->owner = owner;
    state->value5C = value5C;
    state->x = x >> 16;
    state->y = y >> 16;
    state->valueA4 = valueA4;
    state->resourceGroup60 = SpriteResourceFindGroup(2, gResource77A03);
    state->resourceGroup64 = SpriteResourceFindGroup(1, gResourceSpBa04);
    return task;
}

/**
 * Create the larger battle sprite-effect task that pairs the 77A03 character
 * graphics with the TEST_E02 effect group. Positions are 16.16 fixed-point.
 */
AT("00077B44") u8 *CreateLargeBattleSpriteEffectTask(s32 *completion,
    u32 value54, s32 owner, u32 value5C, s32 x, s32 y)
{
    u8 *task = CreateTask(gSecondaryRuntime + owner * 32,
                          sub_08077584, 0, completion,
                          sizeof(struct LargeBattleSpriteEffectTaskState));
    struct LargeBattleSpriteEffectTaskState *state = (void *)(task + 32);

    state->value54 = value54;
    state->owner = owner;
    state->value5C = value5C;
    state->x = x >> 16;
    state->y = y >> 16;
    state->resourceGroup60 = SpriteResourceFindGroup(2, gResource77A03);
    state->resourceGroup64 = SpriteResourceFindGroup(1, gResourceTestE02);
    return task;
}

/** Create a scene-mode task and store its signed mode in the task state. */
AT("000061F0") u8 *CreateSceneModeTask(s16 mode, s32 *result)
{
    s32 signedMode = mode;
    u8 *task = CreateTask(&gMainTaskManager, sub_08006228,
                          0, result, 112);

    if (task == 0)
        return 0;
    *(u16 *)(task + 142) = signedMode;
    return task;
}
AT("000061F0") const u8 CreateSceneModeTaskTail[2] = {0};

/** Create a battle actor's motion task on its owner's per-actor task slot.
 * @param valueA Stored at +120; meaning unresolved.
 * @param owner Battle actor slot; selects the task manager and is recorded
 * at task byte 113.
 * @param valueB Stored at +114; meaning unresolved.
 * @param resource Motion resource, stored at state +72.
 * @param context Motion context, stored at state +76.
 * @param result Optional task completion word.
 * @return The new task. */
AT("000275C4") u8 *CreateBattleMotionTask(s32 valueA, s32 owner, s32 valueB,
                                           void *resource, void *context,
                                           s32 *result)
{
    u8 *task = CreateTask(gSecondaryRuntime + owner * 32,
                          sub_0802761C, 0, result, 104);
    u8 *state = task + 32;
    *(u16 *)(task + 120) = valueA;
    *(u16 *)(task + 114) = valueB;
    *(void **)(state + 72) = resource;
    *(void **)(state + 76) = context;
    task[113] = owner;
    return task;
}

extern s32 RuntimeObjectGetField1A(s32 owner, s32 slot);
extern s32 RuntimeActorGetField352(s32 owner);
/** Create a battle actor-tracking task, snapshotting the actor's current
 * +0x1A field and +0x352 field into the task state at creation time.
 * @param owner Battle actor slot; selects the task manager.
 * @param slot Stored at task byte 72.
 * @param unused Not read by this constructor.
 * @param result Optional task completion word.
 * @return The new task. */
AT("000256F8") u8 *CreateBattleTrackingTask(s32 owner, s32 slot,
                                             s32 unused, s32 *result)
{
    u8 *task = CreateTask(gSecondaryRuntime + owner * 32,
                          sub_08025754, 0, result, 52);
    u8 *state = task + 32;
    task[71] = owner;
    task[72] = slot;
    *(s32 *)(state + 44) = (s16)RuntimeObjectGetField1A((s8)task[71],
                                                        (s8)task[72]);
    *(s32 *)(state + 48) = RuntimeActorGetField352(owner);
    return task;
}

/** Create an 8-byte sprite-reset task running ScriptSpriteResetTask().
 * @param sprite Sprite index, stored at task +32.
 * @param mode Stored at task +36; mode 0 also runs the task's callback
 * immediately instead of waiting for the scheduler.
 * @param result Optional task completion word.
 * @return The new task. */
AT("0001097C") u8 *CreateSpriteResetTask(s32 sprite, s32 mode, s32 *result)
{
    void *manager;
    void (*callback)(void *);
    u8 *task;

    manager = gSecondaryRuntime + SPRITE_RESET_MANAGER_OFFSET;
    callback = ScriptSpriteResetTask;
    task = CreateTask(manager, (void *)callback, 0, result,
                      SPRITE_RESET_TASK_SIZE);
    *(s32 *)(task + SPRITE_RESET_TASK_SPRITE_OFFSET) = sprite;
    *(s32 *)(task + SPRITE_RESET_TASK_MODE_OFFSET) = mode;
    ScriptAddPendingTasks(1);
    if (mode == 0)
        callback(task);
    return task;
}

/** Create the 308-byte dungeon-generation task running sub_080710BC(), the
 * generator's own state machine. Field/parameter names are positional only;
 * see docs/decompilation-notes.md for caller sites and open questions.
 * @param result Optional task completion word.
 * @return NULL if task creation fails; otherwise the new task, after
 * running its own callback once immediately. */
AT("000714CC") u8 *CreateMapGenerationTask(s32 state, s32 mode, s32 field644,
                                           s32 cell, s32 arg5, s32 arg6,
                                           s32 *result)
{
    void *manager;
    void (*callback)(void *);
    u8 *task;
    u8 *payload;

    manager = &gMainTaskManager;
    callback = sub_080710BC;
    task = CreateTask(manager, (void *)callback, 0, result,
                      MAP_GENERATION_TASK_SIZE);
    if (task == 0)
        return 0;
    payload = task + MAP_GENERATION_TASK_PAYLOAD_OFFSET;
    *(s32 *)(payload + MAP_GENERATION_TASK_STATE_OFFSET) = state;
    *(s32 *)(payload + MAP_GENERATION_TASK_FIELD644_OFFSET) = field644;
    *(s32 *)(payload + MAP_GENERATION_TASK_CELL_OFFSET) = cell;
    *(s32 *)(payload + MAP_GENERATION_TASK_ARG5_OFFSET) = arg5;
    *(s32 *)(payload + MAP_GENERATION_TASK_ARG6_OFFSET) = arg6;
    *(s32 *)(task + MAP_GENERATION_TASK_MODE_OFFSET) = mode;
    callback(task);
    return task;
}

/** Create a battle resource task on a per-owner, per-slot task manager.
 * @param owner Battle actor slot; selects the task manager together with
 * slot.
 * @param slot Sub-slot within the owner's task managers.
 * @param resource Resource pointer stored at state +16.
 * @param result Set to 0 on success, -1 if creation fails.
 * @return The new task, or NULL if creation fails. */
AT("000301BC") u8 *CreateBattleResourceTask(s32 owner, s32 slot,
                                             void *resource, s32 *result)
{
    u8 *task = CreateTask(gSecondaryRuntime + owner * 32 + slot * 16,
                          sub_08030218, 0, result, 24);
    if (task == 0) {
        if (result)
            *result = -1;
        return 0;
    }
    {
        u8 *state = task + 32;
        *(s32 *)(task + 32) = owner;
        *(s32 *)(state + 4) = slot;
        *(void **)(state + 16) = resource;
    }
    if (result)
        *result = 0;
    return task;
}

/** Create a battle display-object task on the owner's per-actor task slot.
 * @param owner Battle actor slot; selects the task manager and whether this
 * is the player side (owner == 0).
 * @param slot Stored at state +4; also folded into the +12 id (owner*4+slot).
 * @param resource Resource pointer stored at state +28.
 * @param result Optional task completion word, set to -1 if creation fails.
 * @return The new task, or NULL if creation fails. */
AT("0002A0B8") u8 *CreateBattleObjectTask(s32 owner, s32 slot,
                                           void *resource, s32 *result)
{
    u8 *task = CreateTask(gSecondaryRuntime + owner * 32,
                          sub_0802A118, 0, result, 32);
    if (task == 0) {
        if (result)
            *result = -1;
        return 0;
    }
    {
        u8 *state = task + 32;
        *(s32 *)(task + 32) = owner;
        *(s32 *)(state + 4) = slot;
        *(s32 *)(state + 8) = owner == 0;
        *(u16 *)(state + 12) = owner * 4 + slot;
        *(void **)(state + 28) = resource;
    }
    return task;
}

/** Create the smaller named battle task and resolve its sprite group. */
AT("00027894") u8 *CreateBattleNamedTaskA(s32 owner, s32 slot,
                                           s32 unused, s32 *result)
{
    struct BattleNamedTaskA *task = (struct BattleNamedTaskA *)CreateTask(
        gSecondaryRuntime + owner * 32, sub_080278F4, 0, result, 116);

    task->owner = owner;
    task->slot = slot;
    task->isPrimary = owner == 0;
    task->reset = 0;
    task->resourceGroup = SpriteResourceFindGroup(
        1, gBattleNamedTaskAResourceName);
    return (u8 *)task;
}

/** Create the larger named battle task and resolve its sprite group. */
AT("00026140") u8 *CreateBattleNamedTaskB(s32 owner, s32 slot,
                                           s32 unused, s32 *result)
{
    struct BattleNamedTaskB *task = (struct BattleNamedTaskB *)CreateTask(
        gSecondaryRuntime + owner * 32, sub_080261A4, 0, result, 240);

    task->owner = owner;
    task->slot = slot;
    task->isPrimary = owner == 0;
    task->reset = 0;
    task->resourceGroup = SpriteResourceFindGroup(
        1, gBattleNamedTaskBResourceName);
    return (u8 *)task;
}

/** Create a field-effect task on the owner's per-actor task slot and mark
 * one script wait pending.
 * @param owner Field object slot; selects the task manager.
 * @param slot Stored at state +4.
 * @param a Stored at state +8.
 * @param b Stored at state +20.
 * @param c Stored at state +12.
 * @param d Stored at state +24.
 * @param result Optional task completion word.
 * @return The new task. */
AT("0000E788") u8 *CreateFieldEffectTask(s32 owner, s32 slot, s32 a, s32 b,
                                          s32 c, s32 d, s32 *result)
{
    u8 *task = CreateTask(gSecondaryRuntime + owner * 32,
                          sub_0800E7EC, 0, result, 32);
    u8 *state = task + 32;
    *(s32 *)(task + 32) = owner;
    *(s32 *)(state + 4) = slot;
    *(s32 *)(state + 8) = a;
    *(s32 *)(state + 16) = 0;
    *(s32 *)(state + 20) = b;
    *(s32 *)(state + 12) = c;
    *(s32 *)(state + 24) = d;
    ScriptAddPendingTasks(1);
    return task;
}

/** Create a 16-byte field-command task on the owner's per-actor task slot
 * and run its callback immediately.
 * @param owner Field object slot; selects the task manager.
 * @param a Stored at state +4.
 * @param b Stored at state +8.
 * @param c Stored at state +12.
 * @param result Optional task completion word.
 * @return The new task, after running its own callback once immediately. */
AT("0000ECF8") u8 *CreateFieldCommandTask(s32 owner, s32 a, s32 b, s32 c,
                                           s32 *result)
{
    void *manager;
    void (*callback)(void *);
    u8 *task;
    u8 *state;

    manager = gSecondaryRuntime + owner * 32;
    callback = sub_0800ED5C;
    task = CreateTask(manager, (void *)callback, 0, result, 16);
    state = task + 32;
    *(s32 *)(task + 32) = owner;
    *(s32 *)(state + 4) = a;
    *(s32 *)(state + 8) = b;
    *(s32 *)(state + 12) = c;
    ScriptAddPendingTasks(1);
    callback(task);
    return task;
}

/* Secondary-runtime task managers used by the field command tasks below. */
#define SECONDARY_TASK_MANAGER_2 (gSecondaryRuntime + 2 * 32)
#define SECONDARY_TASK_MANAGER_3 (gSecondaryRuntime + 3 * 32)

/*
 * Field command tasks that start running immediately: each creates a task on
 * a secondary-runtime manager, stores its arguments in the task state, adds
 * the script's pending-task count, and calls its own callback once before
 * returning. The meanings of the stored values are not yet recovered.
 */
#define CREATE_RUNNING_TASK_3(address, name, taskManager, taskCallback)       \
AT(address) u8 *name(s32 value, s32 a, s32 b, s32 *result)                     \
{                                                                              \
    void *manager;                                                             \
    void (*callback)(void *);                                                  \
    u8 *task;                                                                  \
    u8 *state;                                                                 \
                                                                               \
    manager = (taskManager);                                                   \
    callback = (taskCallback);                                                 \
    task = CreateTask(manager, (void *)callback, 0, result, 12);               \
    state = task + 32;                                                         \
    *(s32 *)(task + 32) = value;                                               \
    *(s32 *)(state + 4) = a;                                                   \
    *(s32 *)(state + 8) = b;                                                   \
    ScriptAddPendingTasks(1);                                                  \
    callback(task);                                                            \
    return task;                                                               \
}

/* As above, with two byte flags; a nonzero second flag adds a second pending
 * task for the script to wait on. */
#define CREATE_RUNNING_TASK_7(address, name, taskManager, taskCallback)       \
AT(address) u8 *name(s32 a, s32 b, s32 value, s32 flag16, s32 c,               \
                     s32 waitFlag, s32 *result)                                \
{                                                                              \
    void *manager;                                                             \
    void (*callback)(void *);                                                  \
    u8 *task;                                                                  \
    u8 *state;                                                                 \
                                                                               \
    manager = (taskManager);                                                   \
    callback = (taskCallback);                                                 \
    task = CreateTask(manager, (void *)callback, 0, result, 32);               \
    state = task + 32;                                                         \
    *(s32 *)(task + 32) = value;                                               \
    *(s32 *)(state + 4) = a;                                                   \
    *(s32 *)(state + 12) = b;                                                  \
    *(s32 *)(state + 8) = c;                                                   \
    state[16] = flag16;                                                        \
    state[17] = waitFlag;                                                      \
    if (waitFlag)                                                              \
        ScriptAddPendingTasks(1);                                              \
    ScriptAddPendingTasks(1);                                                  \
    callback(task);                                                            \
    return task;                                                               \
}

CREATE_RUNNING_TASK_7("0000DCF8", CreateTaskDCF8, SECONDARY_TASK_MANAGER_2,
                      sub_0800DD6C)
CREATE_RUNNING_TASK_3("0000E164", CreateTaskE164, SECONDARY_TASK_MANAGER_2,
                      sub_0800E1BC)
CREATE_RUNNING_TASK_7("0000F2DC", CreateTaskF2DC, SECONDARY_TASK_MANAGER_3,
                      sub_0800F350)
CREATE_RUNNING_TASK_3("0000F654", CreateTaskF654, SECONDARY_TASK_MANAGER_3,
                      sub_0800F6AC)
CREATE_RUNNING_TASK_7("0000FFA8", CreateTaskFFA8, SECONDARY_TASK_MANAGER_2,
                      sub_0801001C)

/** Create a 36-byte field-command task on the owner's task manager, add
 * the script's pending tasks, and run its callback once immediately.
 * @param owner Field object slot; selects the task manager and is stored at +4.
 * @param waitFlag Stored at +21; nonzero adds a second pending task.
 * @param result Optional task completion word.
 * @return The new task. */
AT("0000E994") u8 *CreateTaskE994(s32 owner, s32 a, s32 b, s32 value,
                                   s32 flag20, s32 c, s32 waitFlag, s32 *result)
{
    void *manager;
    void (*callback)(void *);
    u8 *task;
    u8 *state;

    manager = gSecondaryRuntime + owner * 32;
    callback = sub_0800EA10;
    task = CreateTask(manager, (void *)callback, 0, result, 36);
    state = task + 32;
    *(s32 *)(task + 32) = value;
    *(s32 *)(state + 4) = owner;
    *(s32 *)(state + 8) = a;
    *(s32 *)(state + 16) = b;
    *(s32 *)(state + 12) = c;
    state[20] = flag20;
    state[21] = waitFlag;
    if (waitFlag)
        ScriptAddPendingTasks(1);
    ScriptAddPendingTasks(1);
    callback(task);
    return task;
}

#define CREATE_PENDING_TASK(address, name, manager, callback)              \
AT(address) u8 *name(s32 value, s32 *result)                               \
{                                                                          \
    u8 *task = CreateTask((manager), (callback), 0, result, 4);             \
    *(s32 *)(task + 32) = value;                                            \
    ScriptAddPendingTasks(1);                                               \
    return task;                                                            \
}

CREATE_PENDING_TASK("0000D8EC", StartPendingEffectB,
                    gSecondaryRuntime + 64, FieldObjectReleaseTask)

/** Wait until a field object is idle, then clear its 44-byte record (the
 * object's sprite is released first if it has one), reset its scales and
 * visibility, and complete the script wait. */
AT("0000D924") static void FieldObjectReleaseTask(void *rawTask)
{
    u8 *task = rawTask;
    struct FieldObjectRecord *record = GameStateGetRecord610(*(u32 *)(task + 32));

    if (record->active)
    {
        if (record->busyBits != 0)
            return;
        if (record->sprite != NULL)
        {
            SpriteAuxiliaryReset(record->sprite);
            HeapFree(NULL, record->sprite);
        }
    }
    CpuFill(record, sizeof(struct FieldObjectRecord), 0);
    record->scaleX = FIELD_OBJECT_SCALE_ONE;
    record->scaleY = FIELD_OBJECT_SCALE_ONE;
    record->visibility = FIELD_OBJECT_VISIBILITY_DEFAULT;
    ScriptCompletePendingTasks(1);
    if (*(s32 **)(task + 24) != 0)
        **(s32 **)(task + 24) = -1;
    FinishTask(task);
}
AT("0000D924") const u8 FieldObjectReleaseTaskTail[2] = {0, 0};

/*
 * Report or wait on an object's busy bits. Each object collection has its own
 * constructor: with @wait zero it reports the tested bit through @busy and
 * returns NULL; otherwise it creates a 12-byte task running @callback, which
 * holds the script until the bit (or any bit, for -1) clears.
 */
#define CREATE_BUSY_WAIT_TASK(address, name, getRecord, busyBits, manager,     \
                              callback)                                         \
AT(address) u8 *name(s32 index, s32 bit, s32 wait, u32 *busy, s32 *result)      \
{                                                                               \
    u8 *record = (u8 *)getRecord(index);                                        \
    u8 *task;                                                                   \
    u8 *state;                                                                  \
                                                                                \
    if (wait == 0)                                                              \
    {                                                                           \
        if (busy != 0)                                                          \
            *busy = *(u16 *)(record + (busyBits)) & (1 << bit);                 \
        return 0;                                                               \
    }                                                                           \
    task = CreateTask((manager), callback, 0, result,                           \
                      BUSY_WAIT_TASK_STATE_SIZE);                               \
    state = task + 32;                                                          \
    *(s32 *)(task + 32) = index;                                                \
    if (bit != -1)                                                              \
        *(s32 *)(state + 4) = 1 << bit;                                         \
    else                                                                        \
        *(s32 *)(state + 4) = bit;                                              \
    *(u32 **)(state + 8) = busy;                                                \
    callback(task);                                                             \
    ScriptAddPendingTasks(1);                                                   \
    return task;                                                                \
}                                                                               \
AT(address) const u8 name##Tail[2] = {0, 0};

CREATE_BUSY_WAIT_TASK("0000E444", CreateFieldObjectBusyWaitTask,
                      GameStateGetRecord610, FIELD_OBJECT_BUSY_BITS_OFFSET,
                      gSecondaryRuntime + 64, FieldObjectBusyWaitTask)
CREATE_BUSY_WAIT_TASK("0000F898", CreateRecord1190BusyWaitTask,
                      GameStateGetRecord1190, RECORD_1190_BUSY_BITS_OFFSET,
                      gSecondaryRuntime + 96, Record1190BusyWaitTask)
CREATE_BUSY_WAIT_TASK("00011340", CreateRecord0B90BusyWaitTask,
                      GameStateGetRecord0B90, RECORD_0B90_BUSY_BITS_OFFSET,
                      gSecondaryRuntime + 64, Record0B90BusyWaitTask)
/* Busy-wait callbacks for the constructors above: report busy while the
 * watched bits are set, then release the pending script task and finish.
 * Both tests jump to one shared label; with a single tested variable agbcc
 * would store that known-zero register as the busy flag (see
 * AGBCC_CODEGEN.md, "A known-zero test value can replace a later = 0
 * store"). */
#define BUSY_WAIT_TASK(address, name, getRecord, busyBits)                     \
AT(address) static void name(void *rawTask)                                    \
{                                                                               \
    struct BusyWaitTask *task = rawTask;                                        \
    struct BusyWaitState *state = &task->state;                                 \
    u8 *record = getRecord(state->index);                                       \
                                                                                \
    if (state->mask == BUSY_WAIT_ANY_BIT)                                  \
    {                                                                           \
        if (*(u16 *)(record + (busyBits)) == 0)                                 \
            goto done;                                                          \
    }                                                                           \
    else if ((*(u16 *)(record + (busyBits)) & state->mask) == 0)           \
    {                                                                           \
        goto done;                                                              \
    }                                                                           \
    if (state->busy)                                                       \
        *state->busy = 1;                                                  \
    return;                                                                     \
done:                                                                           \
    ScriptCompletePendingTasks(1);                                              \
    if (state->busy)                                                       \
        *state->busy = 0;                                                  \
    if (task->completion)                                                       \
        *task->completion = -1;                                                 \
    FinishTask(task);                                                           \
}                                                                               \
AT(address) const u8 name##Tail[2] = {0, 0};

BUSY_WAIT_TASK("0000E4BC", FieldObjectBusyWaitTask,
               GameStateGetRecord610, FIELD_OBJECT_BUSY_BITS_OFFSET)
BUSY_WAIT_TASK("0000F910", Record1190BusyWaitTask,
               GameStateGetRecord1190, RECORD_1190_BUSY_BITS_OFFSET)
BUSY_WAIT_TASK("000113B8", Record0B90BusyWaitTask,
               GameStateGetRecord0B90, RECORD_0B90_BUSY_BITS_OFFSET)

CREATE_PENDING_TASK("0000E6A0", StartPendingFieldEffect,
                    gSecondaryRuntime + value * 32, sub_0800E6D8)
CREATE_PENDING_TASK("0000FC90", StartPendingEffectA,
                    gSecondaryRuntime + 64, EffectSlotReleaseTask)

/** Create a runtime task carrying a copied name string and two values.
 * @param name Copied into the task's inline name buffer at state +12.
 * @param value Stored at state +8.
 * @param other Stored at state +36.
 * @param result Optional task completion word.
 * @return The new task. */
AT("00007134") u8 *CreateNamedRuntimeTask(const char *name, s32 value,
                                           s32 other, s32 *result)
{
    u8 *task = CreateTask(&gMainTaskManager, sub_08007178,
                          0, result, 44);
    u8 *state = task + 32;
    *(s32 *)(state + 8) = value;
    *(s32 *)(state + 36) = other;
    strcpy((char *)state + 12, name);
    return task;
}

/** Create an 8-byte sprite-wait task running ScriptSpriteResetAllTask().
 * @param mode Stored at task +36; mode 0 also runs the task's callback
 * immediately instead of waiting for the scheduler.
 * @param result Optional task completion word.
 * @return The new task. */
AT("00010A2C") u8 *CreateSpriteWaitTask(s32 mode, s32 *result)
{
    void *manager;
    void (*callback)(void *);
    u8 *task;

    manager = gSecondaryRuntime + 64;
    callback = ScriptSpriteResetAllTask;
    task = CreateTask(manager, (void *)callback, 0, result, 8);
    *(s32 *)(task + 36) = mode;
    ScriptAddPendingTasks(1);
    if (mode == 0)
        callback(task);
    return task;
}

/** Create the encounter-transition task and set the secondary runtime's
 * 0x0F24 flag, marking one script wait pending.
 * @param result Optional task completion word.
 * @return The new task. */
AT("0006F620") u8 *CreateEncounterTransitionTask(s32 *result)
{
    u8 *task = CreateTask(&gMainTaskManager, sub_0806F664,
                          0, result, 32);
    *(u16 *)(gSecondaryRuntime + 0x0F24) = 1;
    ScriptAddPendingTasks(1);
    return task;
}

/**
 * @brief Create the encounter reset task and clear all four runtime flags.
 *
 * The flag index is narrowed to the engine's signed 16-bit index width after
 * each increment. agbcc represents that recurrence in the high halfword of
 * its induction register, matching the original routine without hints.
 *
 * @param result Optional task completion word.
 * @return The newly created reset task.
 */
AT("0006EFCC") u8 *CreateEncounterResetTask(s32 *result)
{
    s32 i;
    u8 *task = CreateTask(&gMainTaskManager, sub_0806F018,
                          0, result, 0x3F34);
    for (i = 0; i <= 3; i = (s16)(i + 1))
        RuntimeSetFlagC0(i, 0);
    ScriptAddPendingTasks(1);
    return task;
}

/** Create the map task that processes a signed tile-coordinate pair. */
AT("0006C7AC") struct EngineTask *CreateMapCoordinateTask(s16 mode,
    s16 coordinate, s32 *result)
{
    s32 signedMode = mode;
    s32 signedCoordinate = coordinate;
    u8 *task;
    task = CreateTask(&gMainTaskManager, MapCoordinateTask,
                      0, result, 16);
    *(u16 *)((u8 *)task + 32) = signedMode;
    *(u16 *)((u8 *)task + 36) = signedCoordinate;
    ScriptAddPendingTasks(1);
    return (struct EngineTask *)task;
}

/** Advance a map-coordinate command through field-event launch, wait, and
 * script-completion stages. */
AT("0006C7EC") static void MapCoordinateTask(void *rawTask)
{
    struct MapCoordinateTask *task = rawTask;
    struct MapCoordinateTaskData *data = &task->data;

    switch (task->stage) {
    case 0:
        switch (data->mode) {
        case MAP_COORDINATE_MODE_0:
            CreateFieldEventTask(4, MAP_FIELD_EVENT_X, MAP_FIELD_EVENT_Y,
                data->coordinate, 3, 0,
                &data->eventCompletion);
            break;
        case MAP_COORDINATE_MODE_1:
            CreateFieldEventTask(4, MAP_FIELD_EVENT_X, MAP_FIELD_EVENT_Y,
                data->coordinate, 3, 0,
                &data->eventCompletion);
            break;
        case MAP_COORDINATE_MODE_2:
            CreateFieldEventTask(3, MAP_FIELD_EVENT_X, MAP_FIELD_EVENT_Y,
                data->coordinate, 3, 0,
                &data->eventCompletion);
            break;
        case MAP_COORDINATE_MODE_3:
            CreateFieldEventTask(2, MAP_FIELD_EVENT_X, MAP_FIELD_EVENT_Y,
                data->coordinate, 4, 0,
                &data->eventCompletion);
            break;
        case MAP_COORDINATE_MODE_4:
            CreateFieldEventTask(5, MAP_FIELD_EVENT_X, MAP_FIELD_EVENT_Y,
                data->coordinate, 2, 0,
                &data->eventCompletion);
            break;
        }
        task->stage = 1;
        break;
    case 1:
        if (data->eventCompletion != 0) {
            data->result = data->eventCompletion;
            task->stage = 2;
        }
        break;
    case 2:
        ScriptCompletePendingTasks(1);
        DialogueLoadWindowGraphics(0, TRUE);
        if (task->completion != 0)
            *task->completion = data->result;
        FinishTask(task);
        break;
    }
}

/** Create the encounter setup task and store its initial mode in the final
 * payload word. */
AT("0006FA94") u8 *CreateEncounterSetupTask(s32 value, s32 *result)
{
    s32 savedValue = value;
    u8 *task = CreateTask(&gMainTaskManager, (void *)sub_0806FAC4,
                          0, result, 368);
    u8 *state = task + 32;

    *(s32 *)(state + 336) = savedValue;
    return task;
}

extern void sub_0801A91C(void *task);
extern void sub_0800AEB4(s32 value);
extern void sub_0801C870(void *task);
extern void RuntimeSetFieldEB7(s32 value);

#define TASK_1A8BC_STATE_SIZE 0x6DC
#define TASK_1A8BC_VALUES_OFFSET 0x6C4
#define TASK_1C820_STATE_SIZE 0xD48
#define TASK_1C820_COUNT_OFFSET 0xD44
#define TASK_1C820_MIN_COUNT 3

/** Create the large task handled by sub_0801A91C(), store three halfwords
 * at +0x6C4, call sub_0800AEB4() for @p first and for (@p first == 0), and
 * hold the script. */
AT("0001A8BC") u8 *CreateTask1A8BC(s32 first, s32 second, s32 third, s32 *result)
{
    u8 *task = CreateTask(&gMainTaskManager, sub_0801A91C, 0, result,
                          TASK_1A8BC_STATE_SIZE);

    *(u16 *)(task + TASK_1A8BC_VALUES_OFFSET) = first;
    *(u16 *)(task + TASK_1A8BC_VALUES_OFFSET + 2) = second;
    *(u16 *)(task + TASK_1A8BC_VALUES_OFFSET + 4) = third;
    sub_0800AEB4(first);
    sub_0800AEB4(first == 0);
    ScriptAddPendingTasks(1);
    return task;
}

/** Create the task handled by sub_0801C870(), seeding its +0xD44 count from
 * the secondary runtime's +0xE50 word (at least 3), and hold the script. */
AT("0001C820") u8 *CreateTask1C820(s32 *result)
{
    u8 *task = CreateTask(&gMainTaskManager, sub_0801C870, 0, result,
                          TASK_1C820_STATE_SIZE);

    *(s32 *)(task + TASK_1C820_COUNT_OFFSET) = *(s32 *)RuntimeGetBufferE50();
    if (*(s32 *)(task + TASK_1C820_COUNT_OFFSET) < TASK_1C820_MIN_COUNT)
        *(s32 *)(task + TASK_1C820_COUNT_OFFSET) = TASK_1C820_MIN_COUNT;
    RuntimeSetFieldEB7(1);
    ScriptAddPendingTasks(1);
    return task;
}
