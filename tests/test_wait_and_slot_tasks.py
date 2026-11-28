"""Exercise the busy-wait callbacks, effect-slot release tasks, the object
move task, RuntimeActorRecover and FieldActorResetBattleState."""
from pathlib import Path
import re
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


def extract_function(path, name):
    text = (ROOT / path).read_text()
    match = re.search(r'^AT\("[0-9A-F]+"\)\n?[^\n]*\b' + name + r'\(', text, re.M)
    end = text.index('\n}\n', match.start()) + 3
    return text[match.start():end]


def extract(path, start, end):
    text = (ROOT / path).read_text()
    i = text.index(start)
    return text[i:text.index(end, i) + len(end)]


def run_program(testcase, body, flags=()):
    with tempfile.TemporaryDirectory() as temp:
        folder = Path(temp)
        (folder / 'test.c').write_text(body)
        exe = folder / 'test'
        subprocess.run(['gcc', '-O2', *flags, '-I' + str(ROOT / 'include'),
                        str(folder / 'test.c'), '-o', str(exe)], check=True)
        result = subprocess.run([str(exe)], capture_output=True, text=True)
        testcase.assertEqual(result.returncode, 0, result.stdout + result.stderr)


BUSY_PROGRAM = r'''
static u8 records[2][32];
static int completed, finished;
u8 *GameStateGetRecord610(u32 index) { return records[index]; }
void ScriptCompletePendingTasks(u32 count) { completed += count; }
void FinishTask(void *task) { finished++; }

int main(void)
{
    struct BusyWaitTask task;
    s32 completion = 0;
    u32 busy = 7;

    memset(&task, 0, sizeof(task));
    task.completion = &completion;
    task.state.index = 1;
    task.state.mask = 1 << 2;
    task.state.busy = &busy;
    *(u16 *)(records[1] + 0x1A) = 1 << 2;
    FieldObjectBusyWaitTask(&task);
    assert(busy == 1 && completed == 0 && finished == 0);
    *(u16 *)(records[1] + 0x1A) = 1 << 3;
    FieldObjectBusyWaitTask(&task);
    assert(busy == 0 && completed == 1 && finished == 1 && completion == -1);

    task.state.mask = BUSY_WAIT_ANY_BIT;
    FieldObjectBusyWaitTask(&task);
    assert(busy == 1 && finished == 1);
    return 0;
}
'''

SLOT_PROGRAM = r'''
static struct EffectSlot slots[EFFECT_SLOT_COUNT];
static u8 spriteBlocks[EFFECT_SLOT_COUNT][144];
static int resets, frees, completed;
void *GameStateGetEffectSlot(u32 index) { return &slots[index]; }
void SpriteAuxiliaryReset(void *state) { resets++; }
void HeapFree(struct Heap *heap, void *allocation) { frees++; }
void CpuFill(void *destination, u32 size, u32 value) { memset(destination, value, size); }
void ScriptCompletePendingTasks(u32 count) { completed += count; }
void FinishTask(struct EngineTask *task) { task->state = -1; }

int main(void)
{
    u8 storage[sizeof(struct EngineTask) + 4];
    struct EngineTask *task = (struct EngineTask *)storage;
    s32 completion = 0;
    int i;

    assert(offsetof(struct EffectSlot, scaleX) == 20 && offsetof(struct EffectSlot, activeTasks) == 24);
    memset(storage, 0, sizeof(storage));
    task->state = 1;
    task->completion = (u32 *)&completion;
    *(u32 *)(task + 1) = 3;
    slots[3].active = 1;
    slots[3].activeTasks = 1;
    slots[3].sprites = spriteBlocks[3];
    EffectSlotReleaseTask(task);
    assert(task->state == 1 && frees == 0);
    slots[3].activeTasks = 0;
    EffectSlotReleaseTask(task);
    assert(resets == 2 && frees == 1 && task->state == -1 && completion == -1);
    assert(!slots[3].active && slots[3].mode == 1);
    assert(slots[3].scaleX == 0x100 && slots[3].scaleY == 0x100 && !slots[3].sprites);

    /* Release-all waits for busy slots and leaves inactive ones alone. */
    for (i = 0; i < EFFECT_SLOT_COUNT; i++)
    {
        memset(&slots[i], 0, sizeof(slots[i]));
        slots[i].flags1 = 5;
    }
    slots[1].active = 1;
    slots[1].activeTasks = 2;
    slots[6].active = 1;
    slots[6].sprites = spriteBlocks[6];
    task->state = 1;
    completed = 0;
    EffectSlotReleaseAllTask(task);
    assert(task->state == 1 && completed == 0);
    assert(!slots[6].active && slots[6].mode == 1 && slots[6].flags1 == 0);
    assert(slots[0].flags1 == 5 && slots[1].active);
    slots[1].activeTasks = 0;
    EffectSlotReleaseAllTask(task);
    assert(task->state == -1 && completed == 1 && slots[1].mode == 1);
    return 0;
}
'''

MOVE_PROGRAM = r'''
u8 *gSecondaryRuntime;
static u8 runtime[256];
static s32 fixed18, fixed1C;
static struct TaskManager *manager;
static s32 frames, mode, count;
static const s16 *from, *to;
static s16 *out;
static u32 *done;
s32 RuntimeObjectGetField1A(u32 group, u32 slot) { return 10; }
s32 RuntimeObjectGetField1E(u32 group, u32 slot) { return -20; }
void RuntimeObjectSetFixed18(u32 group, u32 slot, s32 value) { fixed18 = value; }
void RuntimeObjectSetFixed1C(u32 group, u32 slot, s32 value) { fixed1C = value; }
u32 GameStateGetField424C(void) { return 100 << 16; }
u32 GameStateGetField4250(void) { return (u32)(-50 << 16); }
struct EngineTask *CreateInterpolationTask(struct TaskManager *m, s32 delay, s32 f, s32 md,
                                           s32 c, const s16 *a, const s16 *b, s16 *o,
                                           u32 queue, s32 unknown, u32 *d)
{
    manager = m; frames = f; mode = md; count = c; from = a; to = b; out = o; done = d;
    return 0;
}
void FinishTask(struct EngineTask *task) { task->state = -1; }
struct EngineTask *CreateTask(struct TaskManager *m, void (*callback)(struct EngineTask *),
                              u32 queue, u32 *completion, u32 size)
{
    struct EngineTask *task = calloc(1, sizeof(*task) + size);
    task->state = 1;
    task->callback = callback;
    task->completion = completion;
    manager = m;
    return task;
}

int main(void)
{
    struct EngineTask *task;
    struct ObjectMoveTaskState *state;

    gSecondaryRuntime = runtime;
    task = CreateObjectMoveToTargetTask(2, 1, 0, NULL);
    state = (struct ObjectMoveTaskState *)(task + 1);
    assert(manager == (struct TaskManager *)(runtime + 64));
    assert(state->group == 2 && state->slot == 1);
    task->callback(task);
    assert(manager == (struct TaskManager *)(runtime + 64) && frames == 64 && mode == 0);
    assert(count == 2 && from[0] == 10 && from[1] == -20 && to[0] == 100 && to[1] == -50);
    assert(task->stage == 16);
    out[0] = 55;
    out[1] = -7;
    task->callback(task);
    assert(fixed18 == 55 && fixed1C == -7 && task->state == 1);
    *done = 1;
    task->callback(task);
    assert(task->state == -1);
    free(task);
    return 0;
}
'''

RECOVER_PROGRAM = r'''
static struct ActorRecord records[2];
static s32 linked, player;
static s32 shownValue, shownX, shownY;
s32 GameStateGetField425A(void) { return linked; }
u32 SioGetPlayerId(void) { return player; }
void *RuntimeGetActorRecord(u32 actor, u32 part) { return &records[actor]; }
void sub_080238CC(s32 actor, s32 a, s32 x, s32 y, s32 value, s32 b) { shownValue = value; shownX = x; shownY = y; }

int main(void)
{
    records[1].value4A = 30;
    records[1].value4C = 50;
    records[1].fixed18 = 7 << 16;
    records[1].fixed1C = -3 << 16;
    RuntimeActorRecover(1, 0, 15);
    assert(records[1].value4A == 45 && shownValue == 15 && shownX == 7 && shownY == -3);
    RuntimeActorRecover(1, 0, 15);
    assert(records[1].value4A == 50 && shownValue == 5);

    /* Linked: only the local player's actor changes; a zero change marks +0x42. */
    linked = 1;
    player = 0;
    shownValue = -1;
    RuntimeActorRecover(1, 0, 5);
    assert(shownValue == -1);
    player = 1;
    RuntimeActorRecover(1, 0, 5);
    assert(shownValue == 0 && records[1].value42 == 2);
    return 0;
}
'''

RESET_PROGRAM = r'''
static struct ActorRecord record;
static int resets[3], lastField340 = -1, lastF44 = -1;
void *RuntimeGetActorRecord(u32 actor, u32 part) { assert(actor == 1 && part == 2); return &record; }
void sub_08009F44(s32 value) { lastF44 = value; }
void RuntimeActorSetField340(u32 index, u32 value) { lastField340 = index * 10 + value; }
void FieldActorResetSlot(struct FieldActorSlots *actor, s32 slot, s32 enabled)
{
    assert(enabled == 0);
    resets[slot]++;
}

int main(void)
{
    static struct FieldActorSlots actor;
    assert(sizeof(actor.slots) == 0x168);
    actor.actor = 1;
    actor.part = 2;
    actor.value18E = 9;
    actor.value24C = 0x1234;
    FieldActorResetBattleState(&actor);
    assert(actor.value18E == 0 && actor.value24C == 0);
    assert(record.value03 == 1 && record.value37 == 2);
    assert(lastF44 == 1 && lastField340 == 10);
    assert(resets[0] == 1 && resets[1] == 1 && resets[2] == 1);
    return 0;
}
'''

HEADERS = '''
#include <assert.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "gba/types.h"
#define AT(x)
'''


class WaitAndSlotTaskTests(unittest.TestCase):
    def test_busy_wait_callback(self):
        source = 'src/task_constructors.c'
        run_program(self, HEADERS
                    + '#define FIELD_OBJECT_BUSY_BITS_OFFSET 0x1A\n'
                    + 'u8 *GameStateGetRecord610(u32 index);\n'
                    + 'void ScriptCompletePendingTasks(u32 count);\nvoid FinishTask(void *task);\n'
                    + extract(source, 'struct BusyWaitState\n{', '};\n')
                    + extract(source, 'struct BusyWaitTask\n{', '};\n')
                    + '#define BUSY_WAIT_ANY_BIT (-1)\n'
                    + extract(source, '#define BUSY_WAIT_TASK(address', 'name##Tail[2] = {0, 0};\n')
                    + 'BUSY_WAIT_TASK("0000E4BC", FieldObjectBusyWaitTask,\n'
                    + '               GameStateGetRecord610, FIELD_OBJECT_BUSY_BITS_OFFSET)\n'
                    + BUSY_PROGRAM)

    def test_effect_slot_release(self):
        source = 'src/task_adapters.c'
        run_program(self, HEADERS + '#include "heap.h"\n#include "task_manager.h"\n'
                    + '#include "runtime_accessors.h"\n#define static\n'
                    + 'void SpriteAuxiliaryReset(void *state);\n'
                    + 'void CpuFill(void *destination, u32 size, u32 value);\n'
                    + 'void ScriptCompletePendingTasks(u32 count);\n'
                    + extract(source, '#define EFFECT_SLOT_SCALE_ONE', '} while (0)\n')
                    + extract_function(source, 'EffectSlotReleaseTask')
                    + extract_function(source, 'EffectSlotReleaseAllTask')
                    + SLOT_PROGRAM)

    def test_object_move_to_target(self):
        source = 'src/object_motion.c'
        run_program(self, HEADERS + '#include "object_motion.h"\n'
                    + 'extern u8 *gSecondaryRuntime;\n'
                    + 's32 RuntimeObjectGetField1A(u32, u32); s32 RuntimeObjectGetField1E(u32, u32);\n'
                    + 'void RuntimeObjectSetFixed18(u32, u32, s32); void RuntimeObjectSetFixed1C(u32, u32, s32);\n'
                    + 'u32 GameStateGetField424C(void); u32 GameStateGetField4250(void);\n'
                    + '#define OBJECT_MOTION_STAGE_RUN 16\n'
                    + extract(source, '#define GROUP_TASK_MANAGER(group)', '};\n')
                    + extract_function(source, 'CreateObjectMoveToTargetTask')
                    + extract_function(source, 'ObjectMoveToTargetTask')
                    + MOVE_PROGRAM)

    def test_actor_recover(self):
        run_program(self, HEADERS + '#include "runtime_objects.h"\n'
                    + 's32 GameStateGetField425A(void); u32 SioGetPlayerId(void);\n'
                    + 'void sub_080238CC(s32, s32, s32, s32, s32, s32);\n'
                    + extract_function('src/runtime_objects.c', 'RuntimeActorRecover')
                    + RECOVER_PROGRAM)

    def test_field_actor_reset_battle_state(self):
        source = 'src/map_field.c'
        run_program(self, HEADERS + '#include "runtime_objects.h"\n'
                    + '#define FIELD_ACTOR_SLOT_COUNT 5\n'
                    + 'void sub_08009F44(s32); void RuntimeActorSetField340(u32, u32);\n'
                    + extract(source, 'struct FieldActorSlot\n{', '};\n')
                    + extract(source, 'struct FieldActorSlots\n{', '};\n')
                    + 'void FieldActorResetSlot(struct FieldActorSlots *, s32, s32);\n'
                    + extract_function(source, 'FieldActorResetBattleState')
                    + RESET_PROGRAM)


if __name__ == '__main__':
    unittest.main()
