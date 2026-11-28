/* Small engine entry points that supply fixed arguments or initialize a
 * compact state record before handing control to a shared implementation.
 */
#include "gba/types.h"

#include "game_state.h"
#include "interrupt.h"
#include "iwram_work.h"
#include "multi_sio.h"
#include "runtime_state.h"

#include "rom_section.h"

extern void RuntimeSetFieldEE8(s32 value);
extern void RuntimeSetFieldEE9(s32 value);
extern void CpuFill(void *destination, u32 size, u32 value);
extern void *sub_08070EA0(s32 index);
extern s32 sub_08080BC8(s32 arg0, s32 arg1, void *handler);

extern u8 gIwramBase[];
extern void sub_080783A0(void);
extern void sub_080011C0(void);
extern u32 RuntimeGetLinkPlayerIfActive(void);
extern u32 MultiSioCheckPlayerU8(u32 player);
extern void SoundIrqService(void);

/** Do-nothing interrupt handler. It fills the two slots after
 * IntrDummySlot4() in the ROM interrupt handler table and replaces the sound
 * handler when SoundSetIrqMode() disables it. */
AT("000010BC") void IntrDummy(void)
{
}
AT("000010BC") const u8 IntrDummyTail[2] = {0};

/** Do-nothing handler in slot 3 of the ROM interrupt handler table. */
AT("000010C0") void IntrDummySlot3(void)
{
}
AT("000010C0") const u8 IntrDummySlot3Tail[2] = {0};

/** Do-nothing handler in slot 4 of the ROM interrupt handler table. */
AT("000010C4") void IntrDummySlot4(void)
{
}
AT("000010C4") const u8 IntrDummySlot4Tail[2] = {0};

/**
 * @brief VBlank interrupt entry in the IRQ handler table.
 *
 * Exchanges the link packet while a link session is active, restarts the
 * raster DMA (flipping buffers when IWRAM byte 0 is set) and runs
 * sub_080011C0() when byte 0 is set and byte 1 is clear, records the peer watchdog result in game-state +0x425B, and
 * services sound.
 */
AT("000010E8")
void VBlankIntr(void)
{
    s8 *iwram;

    sub_080783A0();
    if (GameStateGetField425A())
    {
        RuntimeBuildInactiveRecordPacket();
        RuntimeExchangeLinkData();
    }
    iwram = (s8 *)gIwramBase;
    RasterDmaUpdate(iwram[0]);
    if (iwram[0] != 0 && iwram[1] == 0)
        sub_080011C0();
    if (GameStateGetField425A())
        GameStateSetField425B(
            (u8)MultiSioCheckPlayerU8((u8)RuntimeGetLinkPlayerIfActive() == 0));
    else
        GameStateSetField425B(0);
    SoundIrqService();
}

/** Serial interrupt entry in the IRQ handler table; runs the link library. */
AT("00001630")
void SerialIntr(void)
{
    MultiSioIntr();
}
AT("00001630") const u8 SerialIntrTail[2] = {0};

/** Clear both status bytes at runtime offsets 0xEE8 and 0xEE9. */
AT("00007678")
void ClearRuntimeStatusBytes(void)
{
    RuntimeSetFieldEE8(0);
    RuntimeSetFieldEE9(0);
}
AT("00007678") const u8 ClearRuntimeStatusBytesTail[2] = {0};

/** Zero a fixed 32-byte block. Named by its literal size; no caller-specific
 * meaning has been recovered. */
AT("00053294")
void Clear32ByteBlock(void *destination)
{
    CpuFill(destination, 32, 0);
}
AT("00053294") const u8 Clear32ByteBlockTail[2] = {0};

/** Zero the 1536-byte battle runtime buffer returned by sub_08070EA0(0). */
AT("00070730")
void ClearBattleRuntimeBuffer(void)
{
    CpuFill(sub_08070EA0(0), 1536, 0);
}
AT("00070730") const u8 ClearBattleRuntimeBufferTail[2] = {0};

/** Forward two arguments to whatever handler is currently registered at the
 * fixed IWRAM slot 0x03005D20, calling through it in register r2 per that
 * handler's calling convention. */
AT("00079D94")
void CallRuntimeHandler(s32 arg0, s32 arg1)
{
    sub_08080BC8(arg0, arg1, *(void **)0x03005D20);
}

/** Zero an 8-byte, two-pointer record and set only its first slot. */
AT("0007F044")
void InitializePointerRecord(void **record, void *value)
{
    CpuFill(record, 8, 0);
    record[0] = value;
}
AT("0007F044") const u8 InitializePointerRecordTail[2] = {0};

extern void *GetBattleDefinition(s32 index);

/* Offsets into the battle runtime buffer returned by
 * GameStateGetBuffer38C0(): the selected arena index and the layout record
 * GetBattleDefinition() resolves it to. */
#define BATTLE_RUNTIME_ARENA_INDEX 0x648
#define BATTLE_RUNTIME_ARENA_LAYOUT 0x658

/** Select a battle arena: store its index and resolved layout record into
 * the buffer returned by GameStateGetBuffer38C0().
 * @param buffer That runtime buffer.
 * @param arenaIndex Arena index to look up and record. */
AT("00070214")
void BattleRuntimeSetArena(void *buffer, u32 arenaIndex)
{
    u8 *runtime = buffer;

    *(void **)(runtime + BATTLE_RUNTIME_ARENA_LAYOUT) =
        GetBattleDefinition(arenaIndex);
    *(u32 *)(runtime + BATTLE_RUNTIME_ARENA_INDEX) = arenaIndex;
}
AT("00070214") const u8 BattleRuntimeSetArenaTail[2] = {0};
