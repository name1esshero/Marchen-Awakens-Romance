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
            'static int flag425A, pending, callbackRuns;',
            's32 GameStateGetField425A(void) { return flag425A; }',
            'static union { u32 align; u8 bytes[128]; } taskStorage;',
            'static void *lastManager, *lastCallback; static s32 *lastResult; static u32 lastSize;',
            'u8 *CreateTask(void *m, void *cb, u32 q, s32 *r, u32 size) {'
            ' lastManager = m; lastCallback = cb; lastResult = r; lastSize = size; (void)q;'
            ' memset(taskStorage.bytes, 0, sizeof(taskStorage.bytes)); return taskStorage.bytes; }',
            'void ScriptAddPendingTasks(s32 count) { pending += count; }',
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
