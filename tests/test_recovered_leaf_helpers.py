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
    return 0;
}
'''


class RecoveredLeafHelperTests(unittest.TestCase):
    def test_helpers_match_reference_behavior(self):
        body = '\n'.join([
            '#include "gba/types.h"',
            '#include "gba/io_reg.h"',
            '#include "map_generation.h"',
            'u8 *gSecondaryRuntime;',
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
