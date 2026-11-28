"""Exercise SoundSetIrqMode against a mapped I/O page and a host IWRAM image."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


def extract(source, start, end):
    i = source.index(start)
    return source[i:source.index(end, i) + len(end)]


PROGRAM = r'''
#include <assert.h>
#include <stdio.h>
#include <sys/mman.h>

u8 gIwramBase[0x8000] __attribute__((aligned(8)));
static int soundServiced;

void DisableDma1AndUpdateSound(void)
{
    soundServiced++;
}

int main(void)
{
    IntrFunc table[13] = {0};

    if (mmap((void *)0x04000000, 0x1000, PROT_READ | PROT_WRITE,
             MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0) != (void *)0x04000000)
    {
        puts("SKIP: cannot map the I/O page");
        return 77;
    }
    *(IntrFunc **)(gIwramBase + INTR_TABLE_IWRAM_OFFSET) = table;

    REG_IE = INTR_FLAG_SERIAL;
    REG_IME = 0;
    SoundSetIrqMode(0);
    assert(gIwramBase[SOUND_IRQ_MODE_IWRAM_OFFSET] == 0);
    assert(table[INTR_SLOT_SOUND] == DisableDma1AndUpdateSound);
    assert(REG_IE == (INTR_FLAG_SERIAL | INTR_FLAG_TIMER2) && REG_IME == 1);
    table[INTR_SLOT_SOUND]();
    assert(soundServiced == 1);

    /* Only the low byte is the mode: 0x100 stores 0 and selects mode 0. */
    SoundSetIrqMode(0x100);
    assert(table[INTR_SLOT_SOUND] == DisableDma1AndUpdateSound);

    SoundSetIrqMode(-1);
    assert((s8)gIwramBase[SOUND_IRQ_MODE_IWRAM_OFFSET] == -1);
    assert(table[INTR_SLOT_SOUND] == IntrDummy);
    assert(REG_IE == INTR_FLAG_SERIAL && REG_IME == 1);
    table[INTR_SLOT_SOUND]();
    IntrDummySlot3();
    IntrDummySlot4();
    assert(soundServiced == 1);
    assert(table[INTR_SLOT_SERIAL] == 0 && table[INTR_SLOT_VBLANK] == 0);
    return 0;
}
'''


class SoundIrqModeTests(unittest.TestCase):
    def test_sound_set_irq_mode(self):
        accessors = (ROOT / 'src/runtime_accessors.c').read_text()
        adapters = (ROOT / 'src/simple_adapters.c').read_text()
        body = '\n'.join([
            '#include "gba/types.h"',
            '#include "gba/io_reg.h"',
            '#include "interrupt.h"',
            'void DisableDma1AndUpdateSound(void);',
            'extern u8 gIwramBase[];',
            extract(accessors, '#define SOUND_IRQ_MODE_IWRAM_OFFSET', '\n'),
            extract(accessors, '#define INTR_TABLE_IWRAM_OFFSET', '\n'),
            extract(adapters, 'AT("000010BC") void IntrDummy(void)', 'IntrDummySlot4Tail[2] = {0};\n'),
            extract(accessors, 'AT("00001A60") void SoundSetIrqMode', '\n}\n'),
        ])
        with tempfile.TemporaryDirectory() as temp:
            folder = Path(temp)
            (folder / 'test.c').write_text(body + PROGRAM)
            exe = folder / 'test'
            subprocess.run(['gcc', '-O2', '-no-pie', '-D', 'AT(x)=', '-I' + str(ROOT / 'include'),
                            str(folder / 'test.c'), '-o', str(exe)], check=True)
            result = subprocess.run([str(exe)], capture_output=True, text=True)
            if result.returncode == 77:
                self.skipTest(result.stdout.strip())
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)

    def test_rom_interrupt_table_names_its_handlers(self):
        text = (ROOT / 'asm/code/code_0800C0.s').read_text()
        table = extract(text, 'gIntrTableTemplate:\n', '\t.4byte 0\n')
        names = [line.split()[1] for line in table.splitlines()[1:]]
        self.assertEqual(names, ['SerialIntr', 'VBlankIntr', 'DisableDma1AndUpdateSound',
                                 'IntrDummySlot3', 'IntrDummySlot4', 'IntrDummy', 'IntrDummy',
                                 '0'])


if __name__ == '__main__':
    unittest.main()
