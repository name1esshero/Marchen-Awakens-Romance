#ifndef RUNTIME_ACCESSORS_H
#define RUNTIME_ACCESSORS_H

#include "gba/types.h"

u32 SioGetPlayerId(void);
u32 MultiSioGetType(void);
u32 MultiSioTestRecvSuccess(u32 player);
void RuntimeAdvanceWord4(void);
void GameStateSetPointer2C(u32 index,void *value);
void *GameStateGetPointer2C(u32 index);
void GameStateSetField60E(u32 value);
u32 GameStateGetField60E(void);
void GameStateSetField12EC(s32 value);
s32 GameStateGetField12EC(void);
s32 GameStateGetField12EE(void);
void GameStateSetField12EE(s32 value);
u32 IwramGetField0810(void);
void IwramSetFlags0810(s32 mode, s32 enabled);
void *RuntimeGetBufferE50(void);
void *GameStateGetRecord610(u32 index);
void *GameStateGetRecord3F3C(u32 index);
void *GameStateGetRecord403C(u32 index);
void *GameStateGetEffectSlot(u32 index);
/* One of the eight 32-byte effect slots at game state +0x413C. */
struct EffectSlot
{
    u8 active:1;
    u8 flags1:3;
    u8 mode:2;           /* 1 after a reset */
    u8 flags6:2;
    u8 unknown01[19];
    u16 scaleX;          /* 8.8 fixed point */
    u16 scaleY;
    u16 activeTasks;     /* tasks still using the slot */
    u8 unknown1A[2];
    u8 *sprites;         /* two sprite auxiliaries, 72 bytes apart */
};
#define EFFECT_SLOT_COUNT 8
void IwramSetField3FD5(u32 value);
s32 IwramGetField3FD5(void);
void SoundSetIrqMode(s32 mode);
s32 SoundGetIrqMode(void);
void InitBufferTable2050(u8 *base);
u32 IwramGetPointer2860(u32 index);
void IwramSetPointer2860(u32 index,u32 value);
void IwramEnableField2870(void);
void IwramClearField2870(void);
u32 IwramGetField2871(void);
u32 IwramGetField2870(void);
void IwramSetField2870(u32 value);
void *GameStateGetBuffer3F38(void);
s32 GameStateGetEntry2768(s32 index);
s32 GameStateGetEntry2AE0(s32 index);
s32 ConsumableInventoryGetSlot(s32 index);
s32 CountConsumableInventoryCopies(s32 id);
s32 GameStateGetEncounterValue(void);
s32 GameStateGetEncounterMode(void);
s32 GameStateGetCurrentEntry3894(void);
void ConsumableInventoryClearSlot(s32 index);

#endif
