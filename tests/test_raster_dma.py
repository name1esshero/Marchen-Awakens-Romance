"""Exercise RasterDmaUpdate against a mapped I/O page."""
from pathlib import Path
import re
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

struct IwramWork0810 gIwramField0810;

int main(void)
{
    struct RasterDma *raster = &gIwramField0810.raster;

    if (mmap((void *)0x04000000, 0x1000, PROT_READ | PROT_WRITE,
             MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0) != (void *)0x04000000)
    {
        puts("SKIP: cannot map the I/O page");
        return 77;
    }
    REG_DMA0CNT_H = 0xFFFF;
    raster->enabled = 0;
    RasterDmaUpdate(1);
    assert(REG_DMA0CNT_H == 0 && raster->buffer == 0);
    assert(REG_DMA0.source == 0 && REG_DMA0.control == 0);

    raster->enabled = 1;
    raster->sources[0] = 0x02000000;
    raster->sources[1] = 0x02000400;
    raster->destination = 0x04000010;
    raster->count = 4;
    RasterDmaUpdate(0);
    assert(REG_DMA0.source == 0x02000000 && REG_DMA0.destination == 0x04000010);
    assert(REG_DMA0.control == (RASTER_DMA_CONTROL | 2) && raster->buffer == 0);
    RasterDmaUpdate(1);
    assert(raster->buffer == 1);
    RasterDmaUpdate(1);
    assert(REG_DMA0.source == 0x02000400 && raster->buffer == 0);
    return 0;
}
'''


class RasterDmaTests(unittest.TestCase):
    def test_raster_dma_update(self):
        source = (ROOT / 'src/runtime_accessors.c').read_text()
        body = '\n'.join([
            '#include "gba/types.h"',
            '#include "gba/io_reg.h"',
            '#include "iwram_work.h"',
            extract(source, '#define RASTER_DMA_CONTROL', 'REG_ADDR_DMA0)\n'),
            extract(source, 'AT("00001C14") void RasterDmaUpdate', '\n}\n'),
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


if __name__ == '__main__':
    unittest.main()
