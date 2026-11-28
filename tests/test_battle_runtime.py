"""Exercise StartBattle, the local actor link record, and the actor flag wait."""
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


PRELUDE = r'''
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include "gba/types.h"
#include "game_tables.h"
#include "runtime_misc.h"
#include "runtime_objects.h"
#include "runtime_state.h"
#include "task_manager.h"
#define AT(x)
'''

LINK_PROGRAM = r'''
static struct ActorRecord actors[4];
static struct LinkActorRecord staging;
static struct RuntimeHistoryEntry current;
static u32 player = 1;
void *RuntimeGetCurrentRecord14C(void) { return &current; }
void *RuntimeGetBufferEB8(void) { return &staging; }
u32 SioGetPlayerId(void) { return player; }
void *RuntimeGetActorRecord(u32 actor, u32 part) { assert(part == 0); return &actors[actor]; }
void CpuCopy(void *destination, const void *source, u32 size) { memcpy(destination, source, size); }

int main(void)
{
    struct LinkActorRecord *published = (struct LinkActorRecord *)&current;
    assert(sizeof(struct LinkActorRecord) == sizeof(struct RuntimeHistoryEntry));
    actors[1].fixed18 = (-12 << 16) | 0x8000;
    actors[1].fixed1C = 34 << 16;
    actors[1].value36 = 0xFD;   /* only the low 3 bits are kept */
    actors[1].value37 = 0x0B;
    actors[1].value38 = 0xFE;   /* only the low 2 bits are kept */
    staging.unknown08Bits9 = 0x55;
    RuntimePublishLocalActorRecord();
    assert(published->x == -12 && published->y == 34);
    assert(published->value36 == 5 && published->value37 == 0xB && published->value38 == 2);
    assert(published->unknown08Bits9 == 0x55);
    return 0;
}
'''

WAIT_PROGRAM = r'''
u8 *gSecondaryRuntime;
static u8 runtime[256];
static struct ActorRecord records[2];
static int pending, completed;
static struct TaskManager *usedManager;

void *RuntimeGetActorRecord(u32 actor, u32 part) { return &records[actor]; }
void ScriptAddPendingTasks(u32 count) { pending += count; }
void ScriptCompletePendingTasks(u32 count) { completed += count; }
void FinishTask(struct EngineTask *task) { task->state = -1; }
struct EngineTask *CreateTask(struct TaskManager *manager, void (*callback)(struct EngineTask *),
                              u32 queue, u32 *completion, u32 size)
{
    struct EngineTask *task = calloc(1, sizeof(*task) + size);
    usedManager = manager;
    task->state = 1;
    task->callback = callback;
    task->completion = completion;
    return task;
}

int main(void)
{
    u32 busy = 99, completion = 0;
    struct EngineTask *task;

    gSecondaryRuntime = runtime;
    records[1].value14 = 1 << 3;

    /* Without waiting, only the bit is reported. */
    assert(CreateActorFlagWaitTask(1, 0, 3, 0, &busy, NULL) == NULL);
    assert(busy == 8 && pending == 0);
    assert(CreateActorFlagWaitTask(1, 0, 2, 0, &busy, NULL) == NULL && busy == 0);

    /* Waiting runs a first pass immediately and counts a pending task. */
    task = CreateActorFlagWaitTask(1, 0, 3, 1, &busy, &completion);
    assert(usedManager == (struct TaskManager *)(runtime + 32));
    assert(pending == 1 && busy == 1 && task->state == 1);
    task->callback(task);
    assert(busy == 1 && completed == 0);
    records[1].value14 = 1 << 4;   /* another bit does not matter */
    task->callback(task);
    assert(busy == 0 && completed == 1 && completion == (u32)-1 && task->state == -1);
    free(task);

    /* Bit -1 waits for every bit to clear. */
    task = CreateActorFlagWaitTask(1, 0, -1, 1, &busy, NULL);
    assert(busy == 1 && task->state == 1);
    records[1].value14 = 0;
    task->callback(task);
    assert(busy == 0 && task->state == -1);
    free(task);
    return 0;
}
'''

START_PROGRAM = r'''
static char log[512];
static u8 blocks[2][32];
static u8 records1190[4][20];
static u8 buffers[4][0x800];
static int partValues;
#define CALL(...) do { char line[64]; snprintf(line, sizeof(line), __VA_ARGS__); strcat(log, line); } while (0)
const u16 gBattleRuntimePresetA[BATTLE_PRESET_SIZE] = {1};
const u16 gBattleRuntimePresetB[BATTLE_PRESET_SIZE] = {2};
void RuntimeSetModeE4B(s32 value) { CALL("mode%d ", value); }
void RuntimeUpdateFiveParts(s32 actor, s32 group) { CALL("five%d,%d ", actor, group); }
void RuntimeReleaseListSpriteAllocations(u32 slot) { CALL("release%u ", slot); }
void RuntimeResetListSlot(u32 slot) { CALL("reset%u ", slot); }
void RuntimeSetFlagC0(u32 bit, s32 enable) { CALL("c0:%u=%d ", bit, enable); }
void GameStateSetField4254(s32 value) { CALL("4254=%d ", value); }
void RuntimeSetFieldEB2(u32 value) { CALL("eb2=%u ", value); }
void RuntimeSetFieldEB3(u32 value) { CALL("eb3=%u ", value); }
void SpriteEngineSetFlag20C(u8 index, s32 set) { CALL("20c:%u=%d ", index, set); }
u8 *RuntimeGetBlock6120(u32 slot, u32 group) { return blocks[slot - 30]; }
void CpuCopy(void *destination, const void *source, u32 size) { memcpy(destination, source, size); }
void CpuFill(void *destination, u32 size, u32 value) { memset(destination, value, size); }
void RuntimePartSetField656(u32 actor, u32 part, s32 value) { assert(value == 5); partValues++; }
u32 IwramGetPointer2860(u32 index) { return (u32)(unsigned long)buffers[index]; }
u8 *GameStateGetRecord1190(u32 index) { return records1190[index]; }
void sub_08009F44(s32 value) { CALL("9f44(%d) ", value); }
void RuntimeActorSetField340(u32 index, u32 value) { CALL("340:%u=%u", index, value); }

int main(void)
{
    memset(records1190, 0xFF, sizeof(records1190));
    memset(buffers, 0xAA, sizeof(buffers));
    StartBattle();
    assert(strcmp(log, "mode1 five1,0 release2 reset2 c0:2=1 4254=1 eb2=1 20c:14=1 "
                       "eb3=1 20c:15=1 9f44(1) 340:1=0") == 0);
    assert(blocks[0][0] == 2 && blocks[1][0] == 1 && partValues == 8);
    assert(buffers[2][0x7FF] == 0 && buffers[3][0] == 0 && buffers[1][0] == 0xAA);
    assert(records1190[2][1] == 0xFB && records1190[3][1] == 0xFB && records1190[1][1] == 0xFF);
    return 0;
}
'''


def run_program(testcase, body, flags=()):
    with tempfile.TemporaryDirectory() as temp:
        folder = Path(temp)
        (folder / 'test.c').write_text(body)
        exe = folder / 'test'
        subprocess.run(['gcc', '-O2', *flags, '-I' + str(ROOT / 'include'),
                        str(folder / 'test.c'), '-o', str(exe)], check=True)
        result = subprocess.run([str(exe)], capture_output=True, text=True)
        testcase.assertEqual(result.returncode, 0, result.stdout + result.stderr)


class BattleRuntimeTests(unittest.TestCase):
    def test_publish_local_actor_record(self):
        run_program(self, PRELUDE + '#include <stdio.h>\n'
                    + 'void *RuntimeGetBufferEB8(void);\nu32 SioGetPlayerId(void);\n'
                    + 'void CpuCopy(void *destination, const void *source, u32 size);\n'
                    + extract_function('src/runtime_core.c', 'RuntimePublishLocalActorRecord')
                    + LINK_PROGRAM)

    def test_actor_flag_wait(self):
        source = 'src/task_adapters.c'
        run_program(self, PRELUDE + '#define static\n'
                    + 'extern u8 *gSecondaryRuntime;\n'
                    + 'void ScriptAddPendingTasks(u32 count);\n'
                    + 'void ScriptCompletePendingTasks(u32 count);\n'
                    + extract(source, '#define ACTOR_TASK_MANAGER(actor)', '};\n')
                    + 'void ActorFlagWaitTask(struct EngineTask *task);\n'
                    + extract_function(source, 'CreateActorFlagWaitTask')
                    + extract_function(source, 'ActorFlagWaitTask')
                    + WAIT_PROGRAM)

    def test_start_battle(self):
        run_program(self, PRELUDE + '#include <stdio.h>\n'
                    + '#define FIELD_SCENE_BUFFER_SIZE 0x800\n'
                    + 'void RuntimeSetFieldEB2(u32); void RuntimeSetFieldEB3(u32);\n'
                    + 'void SpriteEngineSetFlag20C(u8, s32); u32 IwramGetPointer2860(u32);\n'
                    + 'void RuntimePartSetField656(u32, u32, s32); void RuntimeSetModeE4B(s32);\n'
                    + 'void RuntimeUpdateFiveParts(s32, s32); void RuntimeActorSetField340(u32, u32);\n'
                    + 'void RuntimeSetFlagC0(u32, s32); void GameStateSetField4254(s32);\n'
                    + 'void CpuCopy(void *, const void *, u32); void CpuFill(void *, u32, u32);\n'
                    + 'void sub_08009F44(s32);\n'
                    + extract_function('src/runtime_objects.c', 'StartBattle')
                    + START_PROGRAM, flags=('-no-pie', '-Wno-int-to-pointer-cast'))


if __name__ == '__main__':
    unittest.main()
