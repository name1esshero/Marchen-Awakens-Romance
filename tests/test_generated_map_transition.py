"""Check the reconstructed generated-room transition at caller boundaries."""
from pathlib import Path
import importlib.util
import random
import shutil
import struct
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]

HARNESS = r'''
#include <assert.h>
#include <string.h>
#include "map_generation.h"

static u32 records[65536];

static void check(u16 attribute, u32 record, s32 x, s32 y, u16 current)
{
    /* Independent table of ROM-observed exits: attr, direction, slot order,
     * fixed destination coordinate, and cell displacement. */
    static const u16 attributes[] = {304, 302, 301, 303};
    static const u8 slots[4][4] = {
        {0, 1, 2, 3}, {11, 10, 9, 8}, {4, 5, 6, 7}, {15, 14, 13, 12}
    };
    static const s32 steps[] = {-9, 9, 1, -1};
    struct GeneratedFieldMap map, before;
    u32 direction, expectedResult = 0;
    u16 expectedCell = current;
    s32 expectedX = -123, expectedY = -456;
    u32 expectedDirection = 99;
    s32 axis, band;

    memset(&map, 0, sizeof(map));
    map.width = 9;
    map.height = 7;
    map.currentCell = current;
    map.cellRecords = records;
    map.transitionX = expectedX;
    map.transitionY = expectedY;
    map.transitionDirection = expectedDirection;
    before = map;
    records[current] = record;

    for (direction = 0; direction < 4; direction++)
        if (attribute == attributes[direction])
            break;

    if (direction < 4)
    {
        axis = direction < 2 ? x : y;
        /* Four 128-pixel bands. Negative subpixels must fail, not truncate. */
        if (!(record & 0x100) || (axis >= 0 && axis < 512 * 65536))
        {
            expectedDirection = direction;
            expectedX = x;
            expectedY = y;
            switch (direction)
            {
            case 0: expectedY = ((record & 0x100) ? 184 : 500) * 65536 - y; break;
            case 1: expectedY = ((record & 0x100) ? 32 : 44) * 65536; break;
            case 2: expectedX = ((record & 0x100) ? 32 : 44) * 65536; break;
            case 3: expectedX = ((record & 0x100) ? 210 : 468) * 65536; break;
            }
            if (record & 0x100)
            {
                band = axis / (128 * 65536);
                expectedResult = (record >> (16 + slots[direction][band])) & 1;
            }
            else
                expectedResult = !!(record & 0x200);
            if (expectedResult)
                expectedCell = current + steps[direction];
        }
    }

    assert(GeneratedMapTryTransition(&map, x, y, attribute) == expectedResult);
    assert(map.currentCell == expectedCell);
    assert(map.transitionX == expectedX);
    assert(map.transitionY == expectedY);
    assert(map.transitionDirection == expectedDirection);
    assert(records[current] == record);
    map.currentCell = before.currentCell;
    map.transitionX = before.transitionX;
    map.transitionY = before.transitionY;
    map.transitionDirection = before.transitionDirection;
    assert(memcmp(&map, &before, sizeof(map)) == 0);
}

int main(void)
{
    static const s32 positions[] = {
        -128 * 65536, -1, 0, 1,
        128 * 65536 - 1, 128 * 65536, 128 * 65536 + 1,
        256 * 65536 - 1, 256 * 65536, 256 * 65536 + 1,
        384 * 65536 - 1, 384 * 65536, 384 * 65536 + 1,
        512 * 65536 - 1, 512 * 65536, 512 * 65536 + 1
    };
    static const u16 attributes[] = {0, 300, 301, 302, 303, 304, 305, 350, 65535};
    static const u16 currents[] = {0, 31, 65535};
    u32 a, x, y, bit, cell, kind;

    for (a = 0; a < sizeof(attributes) / sizeof(attributes[0]); a++)
        for (x = 0; x < sizeof(positions) / sizeof(positions[0]); x++)
            for (y = 0; y < sizeof(positions) / sizeof(positions[0]); y++)
                for (cell = 0; cell < sizeof(currents) / sizeof(currents[0]); cell++)
                {
                    for (kind = 0; kind < 4; kind++)
                        check(attributes[a], kind * 0x200, positions[x], positions[y],
                              currents[cell]);
                    for (bit = 0; bit < 16; bit++)
                    {
                        check(attributes[a], 0x100 | (1u << (16 + bit)),
                              positions[x], positions[y], currents[cell]);
                        /* Room rules take precedence when both kind bits are set. */
                        check(attributes[a], 0x300 | (1u << (16 + bit)),
                              positions[x], positions[y], currents[cell]);
                    }
                    check(attributes[a], 0x100, positions[x], positions[y], currents[cell]);
                    check(attributes[a], 0xFFFF0100, positions[x], positions[y], currents[cell]);
                }
    return 0;
}
'''


class GeneratedMapTransitionTests(unittest.TestCase):
    def test_exit_bands_connections_side_effects_and_cell_wrap(self):
        with tempfile.TemporaryDirectory() as directory:
            harness = Path(directory) / 'transition.c'
            executable = Path(directory) / 'transition'
            harness.write_text(HARNESS)
            subprocess.run([
                'cc', '-std=c99', '-O2', '-Wall', '-Wextra', '-Werror',
                '-I', str(ROOT / 'include'), str(harness),
                str(ROOT / 'src/nonmatching/generated_map_transition.c'),
                '-o', str(executable),
            ], check=True, capture_output=True, text=True)
            subprocess.run([str(executable)], check=True)

    @unittest.skipUnless(
        (ROOT / 'baserom.gba').exists()
        and (ROOT / 'tools/agbcc/bin/agbcc').exists()
        and importlib.util.find_spec('unicorn')
        and all(shutil.which(tool) for tool in (
            'arm-none-eabi-cpp', 'arm-none-eabi-as', 'arm-none-eabi-objcopy')),
        'requires local baserom, agbcc, ARM binutils, and optional Unicorn',
    )
    def test_agbcc_candidate_against_original_thumb(self):
        """Compare return values and all map bytes against the actual ROM."""
        from unicorn import Uc, UC_ARCH_ARM, UC_MODE_THUMB
        from unicorn.arm_const import (
            UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3,
            UC_ARM_REG_SP, UC_ARM_REG_LR, UC_ARM_REG_PC,
        )

        with tempfile.TemporaryDirectory() as directory:
            base = Path(directory) / 'transition'
            commands = [
                ['arm-none-eabi-cpp', '-nostdinc', '-undef', '-DAGBCC=1',
                 '-Iinclude', '-Itools/agbcc/include',
                 'src/nonmatching/generated_map_transition.c',
                 '-o', str(base.with_suffix('.i'))],
                ['tools/agbcc/bin/agbcc', '-mthumb-interwork', '-O2', '-fhex-asm',
                 str(base.with_suffix('.i')), '-o', str(base.with_suffix('.s'))],
                ['arm-none-eabi-as', '-mcpu=arm7tdmi', '-mthumb-interwork',
                 str(base.with_suffix('.s')), '-o', str(base.with_suffix('.o'))],
                ['arm-none-eabi-objcopy', '-O', 'binary', '-j', '.text',
                 str(base.with_suffix('.o')), str(base.with_suffix('.bin'))],
            ]
            for command in commands:
                subprocess.run(command, cwd=ROOT, check=True, capture_output=True, text=True)
            candidate = base.with_suffix('.bin').read_bytes()

        # This routine is a leaf; its instructions and PC-relative pools form
        # one self-contained .text fragment with no external relocations.
        rom = (ROOT / 'baserom.gba').read_bytes()
        engines = []
        for compiled in (False, True):
            engine = Uc(UC_ARCH_ARM, UC_MODE_THUMB)
            engine.mem_map(0x08000000, 0x1000000)
            engine.mem_write(0x08000000, rom)
            engine.mem_map(0x02000000, 0x40000)
            engine.mem_map(0x03000000, 0x8000)
            if compiled:
                engine.mem_write(0x08071538, candidate)
            engines.append(engine)

        state = bytearray([0x5A] * 0x668)
        struct.pack_into('<HH', state, 0, 9, 7)
        struct.pack_into('<I', state, 0x650, 0x02000000)
        struct.pack_into('<iiI', state, 0x65C, -123, -456, 99)

        def run(engine, attribute, x, y, record, current):
            struct.pack_into('<H', state, 6, current)
            record_bytes = struct.pack('<I', record)
            engine.mem_write(0x03000000, bytes(state))
            engine.mem_write(0x02000000 + current * 4, record_bytes)
            for register, value in zip(
                (UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3),
                (0x03000000, x, y, attribute),
            ):
                engine.reg_write(register, value & 0xFFFFFFFF)
            engine.reg_write(UC_ARM_REG_SP, 0x03007000)
            engine.reg_write(UC_ARM_REG_LR, 0x08000001)
            engine.emu_start(0x08071539, 0x08000000, count=1000)
            self.assertEqual(engine.reg_read(UC_ARM_REG_PC), 0x08000000)
            self.assertEqual(engine.mem_read(0x02000000 + current * 4, 4), record_bytes)
            return engine.reg_read(UC_ARM_REG_R0), bytes(engine.mem_read(0x03000000, 0x668))

        positions = [-128 * 65536, -1, 0, 1] + [
            boundary * 65536 + delta
            for boundary in (128, 256, 384, 512) for delta in (-1, 0, 1)
        ]
        cases = []
        for attribute in (301, 302, 303, 304):
            for position in positions:
                for bit in range(16):
                    for kind in (0x100, 0x300):
                        cases.append((
                            attribute,
                            position if attribute in (302, 304) else 57 * 65536,
                            position if attribute in (301, 303) else 83 * 65536,
                            kind | (1 << (16 + bit)), 31,
                        ))
        rng = random.Random(71538)
        for _ in range(4096):
            cases.append((
                rng.choice((0, 300, 301, 302, 303, 304, 305, 350, 65535)),
                rng.randint(-512 * 65536, 1024 * 65536),
                rng.randint(-512 * 65536, 1024 * 65536),
                rng.getrandbits(32), rng.choice((0, 31, 65535)),
            ))
        for case in cases:
            self.assertEqual(run(engines[0], *case), run(engines[1], *case), case)


if __name__ == '__main__':
    unittest.main()
