"""Exercise the recovered MultiSio link library against mapped GBA registers.

The library reads and writes fixed I/O registers and the BIOS IntrWait flag,
so the host harness maps anonymous pages at 0x03000000 and 0x04000000 before
calling the real src/multi_sio.c. BIOS CpuSet is modelled from its documented
control word.
"""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]

HARNESS = r'''
#include "gba/bios.h"
#include "gba/io_reg.h"
#include "multi_sio.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>

struct MultiSioArea *gMultiSioArea;

void CpuSet(const void *source, void *destination, u32 control)
{
    u32 count = control & 0x1FFFFF;
    u32 i;
    if (control & CPU_SET_32BIT)
        for (i = 0; i < count; i++)
            ((u32 *)destination)[i] = ((const u32 *)source)[(control & CPU_SET_SRC_FIXED) ? 0 : i];
    else
        for (i = 0; i < count; i++)
            ((u16 *)destination)[i] = ((const u16 *)source)[(control & CPU_SET_SRC_FIXED) ? 0 : i];
}

#define IO16(offset) (*(vu16 *)(REG_BASE + (offset)))

static struct MultiSioArea area;

static u32 PacketSum(const struct MultiSioPacket *packet)
{
    u32 sum = 0, i;
    for (i = 0; i < MULTI_SIO_PACKET_HALFWORDS; i++)
        sum += ((const u16 *)packet)[i];
    return sum;
}

static void TestInit(void)
{
    memset(&area, 0xA5, sizeof(area));
    REG_IE = 0xFFFF;
    REG_RCNT = 0x8000;
    MultiSioInit(&area);
    assert(gMultiSioArea == &area);
    assert(REG_IME == 1);
    assert(REG_IE == (0xFFFF & ~INTR_FLAG_TIMER3));
    assert(REG_RCNT == 0);
    assert(REG_SIOCNT == (SIO_MULTI_MODE | SIO_INTR_ENABLE | SIO_115200_BPS));
    assert(area.type == MULTI_SIO_TYPE_CHILD && area.state == MULTI_SIO_STATE_DETECT);
    assert(area.connectedFlags == 0 && area.recvSuccessFlags == 0 && area.status == 0);
    assert(area.sendBufCounter == MULTI_SIO_COUNTER_IDLE);
    assert(area.recvBufCounter == MULTI_SIO_COUNTER_IDLE);
    assert(area.nextSendBuf == &area.sendBuf[0] && area.currentSendBuf == &area.sendBuf[1]);
    assert(area.currentRecvBuf == area.recvBuf[0] && area.lastRecvBuf == area.recvBuf[1]);
    assert(area.recvCheckBuf == area.recvBuf[2]);
}

static void TestSendAndCheck(void)
{
    u32 data[6] = {0x11111111, 0x22222222, 0x33333333, 0x44444444, 0x55555555, 0x66666666};
    u8 out[2 * MULTI_SIO_BLOCK_SIZE];
    struct MultiSioPacket *checked;
    u32 i;

    MultiSioInit(&area);
    area.frameCounter = 5;
    area.connectedFlags = 3;
    area.recvSuccessFlags = 1;
    MultiSioSendDataSet(data);
    assert(area.sendBufFull == TRUE);
    assert(area.nextSendBuf->frameCounter == 5);
    assert(area.nextSendBuf->recvErrorFlags == 2);
    assert(!memcmp(area.nextSendBuf->data, data, sizeof(data)));
    assert((s16)PacketSum(area.nextSendBuf) == MULTI_SIO_CHECKSUM_RESULT);

    /* Deliver the packet intact from player 0 and corrupted from player 1. */
    area.lastRecvBuf[0] = *area.nextSendBuf;
    area.lastRecvBuf[1] = *area.nextSendBuf;
    area.lastRecvBuf[1].data[3] ^= 1;
    area.recvComplete = TRUE;
    area.connectedFlags = 0;
    memset(out, 0xEE, sizeof(out));
    checked = area.lastRecvBuf;

    assert(MultiSioRecvDataCheck(out) == 1);
    assert(area.recvCheckBuf == checked && area.lastRecvBuf == area.recvBuf[2]);
    assert(area.recvComplete == FALSE && area.recvSuccessFlags == 1 && area.connectedFlags == 1);
    assert(!memcmp(out, data, sizeof(data)));
    for (i = MULTI_SIO_BLOCK_SIZE; i < sizeof(out); i++)
        assert(out[i] == 0xEE);
    for (i = 0; i < 6; i++)
        assert(checked[0].data[i] == 0 && checked[1].data[i] == 0);

    /* Nothing completed: no copies, flags cleared, history kept. */
    assert(MultiSioRecvDataCheck(out) == 0);
    assert(area.recvSuccessFlags == 0 && area.connectedFlags == 1);
}

static void TestChildInterrupts(void)
{
    u32 i;

    MultiSioInit(&area);
    area.slaveWaitCounter = 9;
    INTR_CHECK = 0;
    IO16(0x120) = MULTI_SIO_SYNC_DATA;
    IO16(0x122) = 0x1234;
    MultiSioIntr();
    assert(area.recvBufCounter == 0 && area.slaveWaitCounter == 0);
    assert(area.currentRecvBuf == area.recvBuf[1] && area.lastRecvBuf == area.recvBuf[0]);
    assert(INTR_CHECK == INTR_FLAG_SERIAL);
    assert(area.sendBufCounter == MULTI_SIO_COUNTER_IDLE);

    for (i = 0; i < MULTI_SIO_PACKET_HALFWORDS; i++)
    {
        IO16(0x120) = 0x100 + i;
        IO16(0x122) = 0x200 + i;
        MultiSioIntr();
        assert(area.recvComplete == (i == MULTI_SIO_PACKET_HALFWORDS - 1));
    }
    assert(area.recvBufCounter == MULTI_SIO_PACKET_HALFWORDS);
    for (i = 0; i < MULTI_SIO_PACKET_HALFWORDS; i++)
    {
        assert(((u16 *)&area.currentRecvBuf[0])[i] == 0x100 + i);
        assert(((u16 *)&area.currentRecvBuf[1])[i] == 0x200 + i);
    }
}

static void TestParentFrame(void)
{
    struct MultiSioPacket *queued;

    MultiSioInit(&area);
    area.type = MULTI_SIO_TYPE_PARENT;
    area.state = MULTI_SIO_STATE_RUNNING;
    area.startFlag = TRUE;
    area.sendBufFull = TRUE;
    area.sendBufCounter = 7;
    queued = area.nextSendBuf;
    ((u16 *)queued)[0] = 0xCAFE;
    REG_SIOCNT = SIO_MULTI_MODE | (1 << 6);
    IO16(0x10E) = 0;
    MultiSioBeginFrame();
    assert(area.recvBufCounter == MULTI_SIO_RECV_IDLE && area.sendBufFull == FALSE);
    assert(area.sendBufCounter == 0 && area.currentSendBuf == queued);
    assert(area.hardError == 1);
    assert(IO16(0x12A) == MULTI_SIO_SYNC_DATA);
    assert(REG_SIOCNT & SIO_START);
    assert(REG_TM3CNT_H == (TIMER_ENABLE | TIMER_INTR_ENABLE));

    /* The timer-paced interrupt sends the queued packet's halfwords. */
    REG_SIOCNT = SIO_MULTI_MODE;
    IO16(0x120) = 0;
    MultiSioIntr();
    assert(IO16(0x12A) == 0xCAFE && area.sendBufCounter == 1 && area.hardError == 0);
    assert(REG_SIOCNT & SIO_START);
    assert(REG_TM3CNT_H == (TIMER_ENABLE | TIMER_INTR_ENABLE));
    area.sendBufCounter = MULTI_SIO_COUNTER_IDLE;
    MultiSioIntr();
    assert(REG_TM3CNT_H == 0);

    /* Without a queued packet the parent waits. */
    area.sendBufCounter = 3;
    MultiSioBeginFrame();
    assert(area.sendBufCounter == 3);
}

static void TestChildWait(void)
{
    MultiSioInit(&area);
    area.slaveWaitCounter = MULTI_SIO_SLAVE_WAIT_MAX - 1;
    INTR_CHECK = 0;
    MultiSioBeginFrame();
    assert(area.slaveWaitCounter == MULTI_SIO_SLAVE_WAIT_MAX && INTR_CHECK == 0);
    MultiSioBeginFrame();
    assert(area.slaveWaitCounter == MULTI_SIO_SLAVE_WAIT_MAX && INTR_CHECK == INTR_FLAG_SERIAL);

    gMultiSioArea = NULL;
    MultiSioBeginFrame();
}

static void TestMainStatus(void)
{
    u8 recv[2 * MULTI_SIO_BLOCK_SIZE];

    /* SD high, SI low, idle: this console becomes the parent. */
    MultiSioInit(&area);
    REG_IE = INTR_FLAG_SERIAL;
    REG_SIOCNT = SIO_MULTI_MODE | SIO_MULTI_SD;
    assert(MultiSioMain(recv) == MULTI_SIO_PARENT);
    assert(area.type == MULTI_SIO_TYPE_PARENT && area.state == MULTI_SIO_STATE_SYNC);
    assert(REG_IE == INTR_FLAG_TIMER3 && area.frameCounter == 1 && area.status == MULTI_SIO_PARENT);

    /* SI high: a child, still moving to the sync state. */
    MultiSioInit(&area);
    REG_SIOCNT = SIO_MULTI_MODE | SIO_MULTI_SD | SIO_MULTI_SI;
    assert(MultiSioMain(recv) == 0 && area.type == MULTI_SIO_TYPE_CHILD);
    assert(area.state == MULTI_SIO_STATE_SYNC);

    /* Transfer busy while detecting: stay in the detect state. */
    MultiSioInit(&area);
    REG_SIOCNT = SIO_MULTI_MODE | SIO_MULTI_SD | SIO_START;
    MultiSioMain(recv);
    assert(area.state == MULTI_SIO_STATE_DETECT);

    /* Sync counting, then the running state and every status flag. */
    MultiSioInit(&area);
    area.state = MULTI_SIO_STATE_SYNC;
    area.connectedFlags = 2;
    area.syncCounter = MULTI_SIO_SYNC_FRAMES - 1;
    REG_SIOCNT = SIO_MULTI_MODE | (2 << 4);
    MultiSioMain(recv);
    assert(area.syncCounter == MULTI_SIO_SYNC_FRAMES && area.state == MULTI_SIO_STATE_SYNC);
    area.hardError = 1;
    assert(MultiSioMain(recv) == ((2 << MULTI_SIO_CONNECTED_ID_SHIFT) | MULTI_SIO_HARD_ERROR
                                   | MULTI_SIO_ID_OVER_ERROR | (1 << MULTI_SIO_SYNC_DONE_SHIFT)));
    assert(area.state == MULTI_SIO_STATE_RUNNING);
}

static void TestStartStop(void)
{
    MultiSioInit(&area);
    REG_IE = 0;
    MultiSioStart();
    assert(REG_IE == INTR_FLAG_SERIAL && area.startFlag == FALSE);
    MultiSioStopTransfer();
    assert(REG_IE == 0);

    area.type = MULTI_SIO_TYPE_PARENT;
    REG_IE = INTR_FLAG_SERIAL;
    REG_SIOCNT = 0;
    MultiSioStart();
    assert(REG_IE == INTR_FLAG_TIMER3 && area.startFlag == TRUE);
    assert(REG_SIOCNT == (SIO_MULTI_MODE | SIO_INTR_ENABLE | SIO_115200_BPS));
    assert(REG_TM3CNT == MULTI_SIO_TIMER_COUNT);
    MultiSioStopTransfer();
    assert(REG_IE == 0 && area.startFlag == FALSE);
    assert(REG_SIOCNT == (SIO_MULTI_MODE | SIO_115200_BPS));

    area.hardError = TRUE;
    assert(MultiSioGetHardError() == TRUE);
    MultiSioClearHardError();
    assert(area.hardError == FALSE && MultiSioGetHardError() == FALSE);

    REG_IE = 0xFFFF;
    area.startFlag = TRUE;
    MultiSioStop();
    assert(REG_IE == (0xFFFF & ~(INTR_FLAG_SERIAL | INTR_FLAG_TIMER3)));
    assert(area.startFlag == FALSE && REG_TM3CNT == MULTI_SIO_TIMER_COUNT);
}

int main(void)
{
    if (mmap((void *)0x03000000, 0x8000, PROT_READ | PROT_WRITE,
             MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0) != (void *)0x03000000
     || mmap((void *)0x04000000, 0x1000, PROT_READ | PROT_WRITE,
             MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0) != (void *)0x04000000)
    {
        puts("SKIP: cannot map GBA register pages");
        return 77;
    }
    TestInit();
    TestSendAndCheck();
    TestChildInterrupts();
    TestParentFrame();
    TestChildWait();
    TestMainStatus();
    TestStartStop();
    return 0;
}
'''


class MultiSioTests(unittest.TestCase):
    def test_link_library_against_mapped_registers(self):
        with tempfile.TemporaryDirectory() as temp:
            folder = Path(temp)
            (folder / 'test.c').write_text(HARNESS)
            exe = folder / 'test'
            subprocess.run(['gcc', '-O2', '-fno-strict-aliasing', '-no-pie', '-D', 'AT(x)=',
                            '-I' + str(ROOT / 'include'), str(folder / 'test.c'),
                            str(ROOT / 'src/multi_sio.c'), '-o', str(exe)], check=True)
            result = subprocess.run([str(exe)], capture_output=True, text=True)
            if result.returncode == 77:
                self.skipTest(result.stdout.strip())
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)


if __name__ == '__main__':
    unittest.main()
