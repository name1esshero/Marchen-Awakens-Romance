"""Exercise small recovered runtime helpers extracted from their sources."""
from pathlib import Path
import re
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


def extract(path, pattern_end, start):
    source = (ROOT / path).read_text()
    i = source.index(start)
    return source[i:source.index(pattern_end, i) + len(pattern_end)]


def extract_function(path, name):
    source = (ROOT / path).read_text()
    match = re.search(r'^AT\("[0-9A-F]+"\)\n?[^\n]*\b' + name + r'\(', source, re.M)
    end = source.index('\n}\n', match.start()) + 3
    return source[match.start():end]


PROGRAM = r'''
static int freed, finished, steps, zeroResult = 0, player, disables;
void HitRegionDisableAll(void) { disables++; }
static u32 lastValue;
static u8 records[2][24], buffer[24];
void ObjectFreeAuxiliaryResources(struct Object *object) { (void)object; freed++; }
void sub_080285E4(struct Object *object, u32 value) { (void)object; lastValue = value; steps++; }
void FinishTask(struct EngineTask *task) { (void)task; finished++; }
u32 RuntimeReturnZero(void) { return zeroResult; }
u32 SioGetPlayerId(void) { return player; }
void *RuntimeGetRecord17C(s16 index) { return records[index]; }
void *RuntimeGetBufferED0(void) { return buffer; }
void CpuCopy(void *destination, const void *source, u32 size) { memcpy(destination, source, size); }

static char calls[64];
static int callCount, field425A, linkPlayer;
static s32 last425B = 99, lastPeer = -1, lastMode = -9;
static void Call(char c) { calls[callCount++] = c; calls[callCount] = 0; }
void sub_080783A0(void) { Call('S'); }
s32 GameStateGetField425A(void) { return field425A; }
void RuntimeBuildInactiveRecordPacket(void) { Call('P'); }
void RuntimeExchangeLinkData(void) { Call('X'); }
void RasterDmaUpdate(s32 mode) { lastMode = mode; Call('U'); }
void sub_080011C0(void) { Call('B'); }
u32 RuntimeGetLinkPlayerIfActive(void) { return linkPlayer; }
u32 MultiSioCheckPlayerU8(u32 player) { lastPeer = player; return 0x106; }
void GameStateSetField425B(s32 value) { last425B = value; }
void SoundIrqService(void) { Call('Q'); }
u8 gIwramBase[4];

int main(void)
{
    static union { struct EngineTask task; u8 bytes[160]; } storage;
    struct ObjectTaskState *state = (struct ObjectTaskState *)(&storage.task + 1);
    u32 completion = 0;

    state->value50 = 0x1234;
    ObjectTaskB17C(&storage.task);
    assert(steps == 1 && lastValue == 0x1234 && finished == 0);
    storage.task.completion = &completion;
    state->object.flags = OBJECT_TASK_DONE;
    ObjectTaskB17C(&storage.task);
    assert(freed == 1 && finished == 1 && completion == (u32)-1 && steps == 1);

    memset(records[0], 0xAA, 24);
    memset(records[1], 0xBB, 24);
    RuntimeCopyPeerRecord(0);
    assert(buffer[0] == 0);
    player = 0;
    RuntimeCopyPeerRecord(1);
    assert(buffer[0] == 0xBB && buffer[23] == 0xBB);
    player = 1;
    RuntimeCopyPeerRecord(1);
    assert(buffer[0] == 0xAA);
    zeroResult = 1;
    memset(buffer, 0, 24);
    RuntimeCopyPeerRecord(1);
    assert(buffer[0] == 0);

    {
        struct HitRegionDisableWaitState *wait =
            (struct HitRegionDisableWaitState *)(&storage.task + 1);
        s32 watched = 0;
        memset(storage.bytes, 0, sizeof(storage.bytes));
        wait->watched = &watched;
        completion = 0;
        storage.task.completion = &completion;
        finished = 0;
        HitRegionDisableWaitTask(&storage.task);
        assert(disables == 0 && finished == 0 && storage.task.stage == 0);
        watched = -2;
        HitRegionDisableWaitTask(&storage.task);
        assert(disables == 1 && wait->started == 1 && finished == 1 && completion == (u32)-1);
        storage.task.stage = 0x1000;
        watched = 5;
        completion = 0;
        HitRegionDisableWaitTask(&storage.task);
        assert(disables == 1 && finished == 2 && completion == 0);
    }

    {
        static struct FieldActorSlots actor;
        memset(&actor, 0xFF, sizeof(actor));
        FieldActorResetSlot(&actor, 3, 2);
        assert(actor.slotTimers[3] == 0 && actor.slotTimers[2] == 0xFFFF);
        assert(actor.slots[3].pending == 0 && actor.slots[3].enabled == 0);
        assert(actor.slots[3].flagsLow == 31 && actor.slots[3].flagsHigh == 1);
        FieldActorResetSlot(&actor, 3, 1);
        assert(actor.slots[3].enabled == 1 && actor.slots[2].pending == 1);
    }

    /* VBlankIntr: link exchange only while linked; update by IWRAM byte 0. */
    gIwramBase[0] = (u8)-2;
    gIwramBase[1] = 0;
    VBlankIntr();
    assert(!strcmp(calls, "SUBQ") && lastMode == -2 && last425B == 0);
    callCount = 0;
    field425A = 1;
    linkPlayer = 0x100;  /* the low byte selects the peer */
    gIwramBase[1] = 1;
    VBlankIntr();
    assert(!strcmp(calls, "SPXUQ") && lastPeer == 1 && last425B == 6);
    callCount = 0;
    gIwramBase[0] = 0;
    linkPlayer = 1;
    VBlankIntr();
    assert(!strcmp(calls, "SPXUQ") && lastPeer == 0 && lastMode == 0);
    return 0;
}
'''


class RuntimeSmallTaskTests(unittest.TestCase):
    def test_object_task_and_peer_record_copy(self):
        body = '\n'.join([
            '#include "gba/types.h"',
            '#include "task_manager.h"',
            '#include "object.h"',
            '#include "runtime_state.h"',
            '#include <assert.h>',
            '#include <string.h>',
            'void sub_080285E4(struct Object *object, u32 value);',
            'extern u8 gIwramBase[]; void sub_080783A0(void); s32 GameStateGetField425A(void);',
            'void RuntimeBuildInactiveRecordPacket(void); void RuntimeExchangeLinkData(void);',
            'void RasterDmaUpdate(s32 mode); void sub_080011C0(void); u32 RuntimeGetLinkPlayerIfActive(void);',
            'u32 MultiSioCheckPlayerU8(u32 player); void GameStateSetField425B(s32 value); void SoundIrqService(void);',
            'u32 RuntimeReturnZero(void); u32 SioGetPlayerId(void);',
            'void *RuntimeGetBufferED0(void);',
            'void CpuCopy(void *destination, const void *source, u32 size);',
            extract('src/task_adapters.c', '};\n', 'struct ObjectTaskState\n{'),
            '#define OBJECT_TASK_DONE 0x10',
            extract_function('src/task_adapters.c', 'ObjectTaskB17C'),
            extract_function('src/runtime_core.c', 'RuntimeCopyPeerRecord'),
            extract('src/task_adapters.c', '};\n', 'struct HitRegionDisableWaitState\n{'),
            '#define HIT_REGION_DISABLE_WAIT_RUN 0x1000',
            '#define HIT_REGION_DISABLE_WAIT_CANCELLED (-2)',
            'void HitRegionDisableAll(void);',
            extract_function('src/task_adapters.c', 'HitRegionDisableWaitTask'),
            '#define FIELD_ACTOR_SLOT_COUNT 5',
            extract('src/map_field.c', '};\n', 'struct FieldActorSlot\n{'),
            extract('src/map_field.c', '};\n', 'struct FieldActorSlots\n{'),
            extract_function('src/map_field.c', 'FieldActorResetSlot'),
            extract_function('src/simple_adapters.c', 'VBlankIntr'),
        ])
        with tempfile.TemporaryDirectory() as temp:
            folder = Path(temp)
            (folder / 'test.c').write_text(body + PROGRAM)
            subprocess.run(['gcc', '-O2', '-D', 'AT(x)=', '-I' + str(ROOT / 'include'),
                            str(folder / 'test.c'), '-o', str(folder / 'test')], check=True)
            subprocess.run([str(folder / 'test')], check=True)


if __name__ == '__main__':
    unittest.main()
