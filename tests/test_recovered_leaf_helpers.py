"""Exercise small recovered helpers extracted from their real source files.

Each helper is copied out of its matching source file (with the macros and
constants it uses) and compiled on its own against the project headers.
"""
from pathlib import Path
import re
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


def extract_function(path, name):
    source = (ROOT / path).read_text()
    match = re.search(r'^AT\("[0-9A-F]+"\)\n?[^\n]*\b' + name + r'\(', source, re.M)
    if match is None:
        raise AssertionError(name + ' not found in ' + path)
    end = source.index('\n}\n', match.start()) + 3
    return source[match.start():end]


def extract_struct(path, name):
    source = (ROOT / path).read_text()
    start = source.index('struct ' + name + '\n{')
    return source[start:source.index('};', start) + 2] + '\n'


def extract_invocations(path, macro):
    source = (ROOT / path).read_text()
    return '\n'.join(m.group(0) for m in
                     re.finditer(r'^' + macro + r'\(.*?\)\s*$', source, re.M | re.S)) + '\n'


def extract_defines(path, names):
    source = (ROOT / path).read_text()
    lines = []
    for name in names:
        match = re.search(r'^#define ' + name + r'\b.*?(?<!\\)$', source, re.M | re.S)
        if match is None:
            raise AssertionError(name + ' not defined in ' + path)
        lines.append(match.group(0))
    return '\n'.join(lines) + '\n'


PROGRAM = r'''
#include <assert.h>
#include <string.h>

static int reference_offscreen(int x, int y, int hw, int hh)
{
    return (x + hw < 0 || x - hw > 240 || y + hh < 0 || y - hh > 160) ? -1 : 0;
}

int main(void)
{
    static union { u32 align; u8 bytes[0x4000]; } secondary;
    struct GeneratedFieldMap map;
    s32 x, y;
    s16 first, second;
    int px, py, hw;

    for (px = -40; px <= 280; px += 7)
        for (py = -40; py <= 200; py += 9)
            for (hw = 0; hw <= 24; hw += 6)
                assert(IsRectOffScreen(px, py, hw, hw / 2) == reference_offscreen(px, py, hw, hw / 2));
    assert(IsRectOffScreen(-8, 80, 8, 8) == 0 && IsRectOffScreen(-9, 80, 8, 8) == -1);
    assert(IsRectOffScreen(248, 80, 8, 8) == 0 && IsRectOffScreen(249, 80, 8, 8) == -1);
    assert(IsRectOffScreen(120, 168, 8, 8) == 0 && IsRectOffScreen(120, 169, 8, 8) == -1);

    memset(&map, 0, sizeof(map));
    map.transitionX = -0x12345678;
    map.transitionY = 0x7F0000;
    GeneratedMapGetTransitionPosition(&map, &x, &y);
    assert(x == -0x12345678 && y == 0x7F0000);

    /* Actor 1, part 2: integer halves of the 16.16 words at +0x20/+0x24. */
    gSecondaryRuntime = secondary.bytes;
    {
        u8 *record = secondary.bytes + ACTOR_RECORD_SIZE + ACTOR_RECORD_HEADER_OFFSET
                   + 2 * ACTOR_PART_RECORD_SIZE + ACTOR_PART_RECORDS_OFFSET;
        *(s16 *)(record + 0x22) = -321;
        *(s16 *)(record + 0x26) = 1234;
        RuntimeActorPartGetFixed20And24(1, 2, &first, &second);
        assert(first == -321 && second == 1234);
    }
    {
        static struct FieldActorPairFlags a, b;
        a.pairA = 3; a.pairB = 3; a.low = 5; a.high = 1;
        b.pairA = 1; b.pairB = 0;
        flag425A = 0;
        assert(FieldActorClearFlagPair(&a, &b, 0) == 0 && a.pairB == 3);
        flag425A = 1;
        assert(FieldActorClearFlagPair(&a, &b, 0) == 1 && a.pairB == 0 && a.pairA == 3);
        assert(FieldActorClearFlagPair(&a, &b, 1) == 0 && a.pairA == 3);
        b.pairB = 2;
        assert(FieldActorClearFlagPair(&a, &b, 1) == 1 && a.pairA == 0);
        assert(a.low == 5 && a.high == 1);
    }

    {
        s32 completion;
        u8 *task;
        gSecondaryRuntime = secondary.bytes;
        task = CreateTaskDCF8(11, 12, 13, 0x1FF, 14, 0x100, &completion);
        assert(task == taskStorage.bytes && lastManager == secondary.bytes + 64);
        assert(lastCallback == (void *)sub_0800DD6C && lastSize == 32 && lastResult == &completion);
        assert(*(s32 *)(task + 32) == 13 && *(s32 *)(task + 36) == 11 && *(s32 *)(task + 44) == 12);
        assert(*(s32 *)(task + 40) == 14 && task[48] == 0xFF && task[49] == 0);
        /* A waitFlag whose low byte is zero still adds the second pending task. */
        assert(pending == 2 && callbackRuns == 1);
        task = CreateTaskF654(21, 22, 23, 0);
        assert(lastManager == secondary.bytes + 96 && lastSize == 12);
        assert(*(s32 *)(task + 32) == 21 && *(s32 *)(task + 36) == 22 && *(s32 *)(task + 40) == 23);
        assert(pending == 3 && callbackRuns == 2);
        task = CreateTaskE994(5, 31, 32, 33, 0x1234, 34, 0, &completion);
        assert(lastManager == secondary.bytes + 5 * 32 && lastSize == 36);
        assert(*(s32 *)(task + 36) == 5 && *(s32 *)(task + 40) == 31 && *(s32 *)(task + 48) == 32);
        assert(*(s32 *)(task + 44) == 34 && task[52] == 0x34 && task[53] == 0);
        assert(pending == 4 && callbackRuns == 3);
    }

    {
        s32 completion = 0, out;
        static u8 bits[4];
        pending = 0;
        returnArgumentCalls = 0;
        assert(CreateTimedInputWaitTask(0, 1, 2, &completion) == 1 && completion == -1);
        assert(CreateTimedInputWaitTask(3, 2, KEY_A, &completion) == 1 && pending == 1);
        assert(lastCallback == (void *)TimedInputWaitTask && returnArgumentCalls == 3);
        assert(*(s32 *)(taskStorage.bytes + 32) == 3);
        assert(*(s16 *)(taskStorage.bytes + 36) == 2 && *(u16 *)(taskStorage.bytes + 38) == KEY_A);
        /* The callback is checked through its struct (host pointers are wider
         * than the target's, so the constructor's raw offsets differ). */
        {
            struct TimedInputWaitTask *wait = (struct TimedInputWaitTask *)taskStorage.bytes;
            memset(taskStorage.bytes, 0, sizeof(taskStorage.bytes));
            wait->completion = &completion;
            wait->data.framesLeft = 3;
            wait->data.inputSlot = 2;
            wait->data.keyMask = KEY_A;
            completion = 0;
            TimedInputWaitTask(taskStorage.bytes);
            assert(finishes == 0 && lastKeySlot == 2 && lastKeyMask == KEY_A && wait->data.framesLeft == 2);
            keysPressed = 1;
            TimedInputWaitTask(taskStorage.bytes);
            assert(finishes == 1 && completed == 1 && completion == -1);
            keysPressed = 0;
            wait->data.framesLeft = 0;
            TimedInputWaitTask(taskStorage.bytes);
            assert(finishes == 2);
        }
        failCreate = 1;
        assert(CreateTimedInputWaitTask(5, 0, 0, 0) == 0x7FFF);
        failCreate = 0;

        bits[0] = 0x81;
        StartBitWait(1, bits, &out, 1, 0);
        assert(out == 0);
        StartBitWait(0, bits, &out, 0, 0);
        assert(out == 1);
        callbackRuns = 0;
        pending = 0;
        StartBitWait(7, bits, &out, 1, &completion);
        assert(out == (s8)0x81 && pending == 1 && lastCallback == (void *)BitWaitTask);
        assert(finishes == 2);
        bits[0] = 0;
        BitWaitTask(taskStorage.bytes);
        assert(finishes == 3);
    }

    {
        struct HitBounds out;
        definition.bounds[3].left = -4;
        definition.bounds[3].top = -10;
        definition.bounds[3].right = 6;
        definition.bounds[3].bottom = 2;
        BattleCharacterGetTranslatedBounds(9, 3, 0x10064, -20, &out);
        assert(lastDefinition == 9);
        assert(out.left == 96 && out.right == 106 && out.top == -30 && out.bottom == -18);
    }

    {
        u32 busy = 7;
        s32 completion = 0;
        struct FieldObjectRecord *record = &fieldObjects[2];
        memset(fieldObjects, 0, sizeof(fieldObjects));
        record->active = 1;
        record->busyBits = 0x14;
        assert(CreateFieldObjectBusyWaitTask(2, 2, 0, &busy, 0) == 0 && busy == 4);
        assert(CreateFieldObjectBusyWaitTask(2, 3, 0, &busy, 0) == 0 && busy == 0);
        pending = 0;
        busyWaitRuns = 0;
        assert(CreateFieldObjectBusyWaitTask(2, -1, 1, &busy, &completion) == taskStorage.bytes);
        assert(busyWaitRuns == 1 && pending == 1 && lastCallback == (void *)FieldObjectBusyWaitTask);
        assert(*(s32 *)(taskStorage.bytes + 32) == 2 && *(s32 *)(taskStorage.bytes + 36) == -1);
        CreateFieldObjectBusyWaitTask(2, 4, 1, &busy, &completion);
        assert(*(s32 *)(taskStorage.bytes + 36) == 16);

        /* The release task waits while busy, then clears the record. */
        *(s32 *)(taskStorage.bytes + 32) = 2;
        finishes = 0;
        FieldObjectReleaseTask(taskStorage.bytes);
        assert(finishes == 0 && record->busyBits == 0x14);
        record->busyBits = 0;
        record->sprite = &busy;
        record->scaleX = 7;
        FieldObjectReleaseTask(taskStorage.bytes);
        assert(finishes == 1 && spriteResetCount == 1 && heapFreeCount == 1);
        assert(record->active == 0 && record->sprite == 0 && record->scaleX == 0x100 && record->scaleY == 0x100);
        assert(record->visibility == 3 && record->busyBits == 0);

        /* The other two collections test their own busy-bit offsets. */
        *(u16 *)(records1190[1] + 0x12) = 2;
        *(u16 *)(records0B90[3] + 0x1A) = 8;
        assert(CreateRecord1190BusyWaitTask(1, 1, 0, &busy, 0) == 0 && busy == 2);
        assert(CreateRecord0B90BusyWaitTask(3, 3, 0, &busy, 0) == 0 && busy == 8);
        busyWaitRuns = 0;
        CreateRecord1190BusyWaitTask(1, 1, 1, &busy, 0);
        assert(busyWaitRuns == 10 && lastManager == secondary.bytes + 96);
        CreateRecord0B90BusyWaitTask(3, 3, 1, &busy, 0);
        assert(busyWaitRuns == 110 && lastManager == secondary.bytes + 64);
    }

    {
        u8 *task;
        static s32 e50;
        eb7 = -1;
        aeb4Count = 0;
        pending = 0;
        task = CreateTask1A8BC(0, 7, -1, 0);
        assert(lastSize == TASK_1A8BC_STATE_SIZE && lastCallback == (void *)sub_0801A91C);
        assert(*(u16 *)(task + 0x6C4) == 0 && *(u16 *)(task + 0x6C6) == 7 && *(u16 *)(task + 0x6C8) == 0xFFFF);
        assert(aeb4Count == 2 && aeb4Values[0] == 0 && aeb4Values[1] == 1 && pending == 1);
        CreateTask1A8BC(5, 0, 0, 0);
        assert(aeb4Values[2] == 5 && aeb4Values[3] == 0);
        bufferE50 = &e50;
        e50 = 1;
        task = CreateTask1C820(0);
        assert(*(s32 *)(task + 0xD44) == 3 && eb7 == 1 && pending == 3);
        e50 = 9;
        task = CreateTask1C820(0);
        assert(*(s32 *)(task + 0xD44) == 9);
    }

    {
        static u8 actorRecord[0x80];
        struct SpriteUiInit *ui = (struct SpriteUiInit *)(actorRecord + 100);
        actorRecordResult = actorRecord;
        field352 = 0;
        assert(SpriteUiSetupForActorArm(1, 2, 3) == 0 && ui->unknown04 == 0xFFFF);
        field352 = 262;
        assert(SpriteUiSetupForActorArm(1, 2, 3) == 0);
        field352 = 40;
        armAccepted = 0;
        assert(SpriteUiSetupForActorArm(1, 2, 3) == 0 && lastArm == 40 && lastArmValue == 48);
        armAccepted = 0x10000;  /* only the low halfword counts */
        assert(SpriteUiSetupForActorArm(1, 2, 3) == 0);
        armAccepted = 1;
        assert(SpriteUiSetupForActorArm(1, 2, 3) == 1 && ui->unknown04 == 40);
    }
    return 0;
}
'''


class RecoveredLeafHelperTests(unittest.TestCase):
    def test_helpers_match_reference_behavior(self):
        body = '\n'.join([
            '#include "gba/types.h"',
            '#include <assert.h>',
            '#include <string.h>',
            '#include "gba/io_reg.h"',
            '#include "map_generation.h"',
            'u8 *gSecondaryRuntime;',
            'static int flag425A, pending, callbackRuns, failCreate;',
            's32 GameStateGetField425A(void) { return flag425A; }',
            'static union { u32 align; u8 bytes[0x1000]; } taskStorage;',
            'static void *lastManager, *lastCallback; static s32 *lastResult; static u32 lastSize;',
            'u8 *CreateTask(void *m, void *cb, u32 q, s32 *r, u32 size) {'
            ' lastManager = m; lastCallback = cb; lastResult = r; lastSize = size; (void)q;'
            ' if (failCreate) return 0; memset(taskStorage.bytes, 0, sizeof(taskStorage.bytes)); return taskStorage.bytes; }',
            'void ScriptAddPendingTasks(s32 count) { pending += count; }',
            'static u8 gMainTaskManager;',
            'static void Run(void *task) { assert(task == taskStorage.bytes); callbackRuns++; }',
            'void sub_0800DD6C(void *t) { Run(t); } void sub_0800E1BC(void *t) { Run(t); }',
            'void sub_0800F350(void *t) { Run(t); } void sub_0800F6AC(void *t) { Run(t); }',
            'void sub_0801001C(void *t) { Run(t); } void sub_0800EA10(void *t) { Run(t); }',
            extract_struct('src/map_field.c', 'FieldActorPairFlags'),
            extract_function('src/map_field.c', 'FieldActorClearFlagPair'),
            extract_defines('src/task_constructors.c', [
                'SECONDARY_TASK_MANAGER_2', 'SECONDARY_TASK_MANAGER_3',
                'CREATE_RUNNING_TASK_3', 'CREATE_RUNNING_TASK_7']),
            extract_invocations('src/task_constructors.c', 'CREATE_RUNNING_TASK_[37]'),
            extract_function('src/task_constructors.c', 'CreateTaskE994'),
            'static int returnArgumentCalls, keysPressed, finishes, completed;',
            'static u32 lastKeySlot; static u16 lastKeyMask;',
            'u32 RuntimeReturnArgument(u32 value) { returnArgumentCalls++; return value; }',
            'u32 KeyInputConsumePressed(u16 mask, u32 slot) { lastKeyMask = mask; lastKeySlot = slot; return keysPressed; }',
            'u32 BitTest(const u8 *bits, u32 index) { return (bits[index >> 3] >> (index & 7)) & 1; }',
            'void ScriptCompletePendingTasks(u32 count) { completed += count; }',
            'void FinishTask(void *task) { (void)task; finishes++; }',
            '#define KEY_A 1',
            extract_struct('src/task_constructors.c', 'TimedInputWaitData'),
            extract_struct('src/task_constructors.c', 'TimedInputWaitTask'),
            extract_struct('src/task_constructors.c', 'BitWaitTask'),
            '#define TIMED_INPUT_WAIT_FAILED 0x7FFF',
            'static void TimedInputWaitTask(void *rawTask); static void BitWaitTask(void *rawTask);',
            extract_function('src/task_constructors.c', 'CreateTimedInputWaitTask'),
            extract_function('src/task_constructors.c', 'TimedInputWaitTask'),
            extract_function('src/task_constructors.c', 'StartBitWait'),
            extract_function('src/task_constructors.c', 'BitWaitTask'),
            '#include "battle_character.h"',
            '#include "hit_region.h"',
            'static struct BattleCharacterDefinition definition; static u32 lastDefinition;',
            'const struct BattleCharacterDefinition *RuntimeGetBattleCharacterDefinition(u32 index)'
            ' { lastDefinition = index; return &definition; }',
            extract_function('src/hit_region.c', 'BattleCharacterGetTranslatedBounds'),
            'static int aeb4Count, aeb4Values[8]; static s32 eb7, *bufferE50;',
            'void sub_0801A91C(void *task) { (void)task; }',
            'void sub_0801C870(void *task) { (void)task; }',
            'void sub_0800AEB4(s32 value) { aeb4Values[aeb4Count++] = value; }',
            'void *RuntimeGetBufferE50(void) { return bufferE50; }',
            'void RuntimeSetFieldEB7(s32 value) { eb7 = value; }',
            extract_defines('src/task_constructors.c', [
                'TASK_1A8BC_STATE_SIZE', 'TASK_1A8BC_VALUES_OFFSET', 'TASK_1C820_STATE_SIZE',
                'TASK_1C820_COUNT_OFFSET', 'TASK_1C820_MIN_COUNT']),
            extract_function('src/task_constructors.c', 'CreateTask1A8BC'),
            extract_function('src/task_constructors.c', 'CreateTask1C820'),
            '#include "sprite_ui.h"',
            'static u8 *actorRecordResult; static s32 field352, armAccepted, lastArm, lastArmValue;',
            'void *RuntimeGetActorRecord(u32 actor, u32 part) { assert(actor == 1 && part == 2); return actorRecordResult; }',
            's32 RuntimeActorGetField352(u32 actor) { assert(actor == 3); return field352; }',
            's32 RuntimeObjectGetField48(u32 actor, u32 part) { (void)actor; (void)part; return 48; }',
            's32 sub_08056774(s32 arm, s32 value) { lastArm = arm; lastArmValue = value; return armAccepted; }',
            extract_defines('src/sprite_ui.c', ['SPRITE_UI_RECORD_OFFSET', 'SPRITE_UI_NO_ARM', 'SPRITE_UI_EXCLUDED_ARM']),
            extract_function('src/sprite_ui.c', 'SpriteUiSetupForActorArm'),
            extract_struct('src/task_constructors.c', 'FieldObjectRecord'),
            '#define FIELD_OBJECT_SCALE_ONE 0x100',
            '#define FIELD_OBJECT_VISIBILITY_DEFAULT 3',
            extract_defines('src/task_constructors.c', [
                'BUSY_WAIT_TASK_STATE_SIZE', 'FIELD_OBJECT_BUSY_BITS_OFFSET',
                'RECORD_1190_BUSY_BITS_OFFSET', 'RECORD_0B90_BUSY_BITS_OFFSET',
                'CREATE_BUSY_WAIT_TASK']),
            'static struct FieldObjectRecord fieldObjects[4];',
            'static int busyWaitRuns, spriteResetCount, heapFreeCount;',
            'void *GameStateGetRecord610(u32 index) { return &fieldObjects[index]; }',
            'void FieldObjectBusyWaitTask(void *task) { (void)task; busyWaitRuns++; }',
            'void Record1190BusyWaitTask(void *task) { (void)task; busyWaitRuns += 10; }',
            'void Record0B90BusyWaitTask(void *task) { (void)task; busyWaitRuns += 100; }',
            'static u8 records1190[4][20], records0B90[4][28];',
            'u8 *GameStateGetRecord1190(u32 index) { return records1190[index]; }',
            'void *GameStateGetRecord0B90(u32 index) { return records0B90[index]; }',
            'void SpriteAuxiliaryReset(void *state) { (void)state; spriteResetCount++; }',
            'void HeapFree(void *heap, void *p) { assert(heap == 0 && p != 0); heapFreeCount++; }',
            'void CpuFill(void *d, u32 size, u32 value) { memset(d, value, size); }',
            'static void FieldObjectReleaseTask(void *rawTask);',
            extract_function('src/task_constructors.c', 'FieldObjectReleaseTask'),
            extract_invocations('src/task_constructors.c', 'CREATE_BUSY_WAIT_TASK'),
            extract_defines('src/runtime_objects.c', [
                'ACTOR_RECORD_SIZE', 'ACTOR_RECORD_HEADER_OFFSET',
                'ACTOR_PART_RECORD_SIZE', 'ACTOR_PART_RECORDS_OFFSET',
                'ACTOR_PART_RECORD_SETUP']),
            extract_function('src/geometry.c', 'IsRectOffScreen'),
            extract_function('src/mapping.c', 'GeneratedMapGetTransitionPosition'),
            extract_function('src/runtime_objects.c', 'RuntimeActorPartGetFixed20And24'),
        ])
        with tempfile.TemporaryDirectory() as temp:
            folder = Path(temp)
            (folder / 'test.c').write_text(body + PROGRAM)
            subprocess.run(['gcc', '-O2', '-D', 'AT(x)=', '-I' + str(ROOT / 'include'),
                            str(folder / 'test.c'), '-o', str(folder / 'test')],
                           check=True)
            subprocess.run([str(folder / 'test')], check=True)


if __name__ == '__main__':
    unittest.main()
