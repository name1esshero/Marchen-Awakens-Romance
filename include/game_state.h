#ifndef GAME_STATE_H
#define GAME_STATE_H

#include "gba/types.h"

/* Offset of the main-runtime root pointer within IWRAM. This is a fixed RAM
 * layout field, not a ROM address. */
#define GAME_STATE_ROOT_IWRAM_OFFSET 0x3FDC

#define GAME_STATE_EFFECT_SLOTS_OFFSET 0x413C
#define GAME_STATE_EFFECT_SLOT_SIZE 32

/** Fixed IWRAM prefix ending in the pointer to the main game-state object. */
struct IwramGameStateRootLayout
{
    u8 unknown00[GAME_STATE_ROOT_IWRAM_OFFSET];
    u8 *gameState;
};

/* Main runtime root cached in IWRAM. The historical name is retained from
 * the map-generation code that first recovered this slot. */
extern u8 *gMapGenerationRoot;

/* Accessors for the main runtime object. Offset-based names are intentional:
 * callers establish storage type and signedness, but not every gameplay name
 * has been proved yet. */
u32 GameStateGetField4240(void);
void GameStateSetField4240(u32 value);
u32 GameStateGetField4256(void);
void GameStateSetField4256(u32 value);
s32 GameStateGetField4246(void);
void GameStateSetField4246(s32 value);
s32 GameStateGetField4248(void);
void GameStateSetField4248(s32 value);
void GameStateSetField4254(s32 value);
s32 GameStateGetField4254(void);
s32 GameStateGetField4244(void);
void GameStateSetField4244(s32 value);
s32 GameStateGetField4245(void);
void GameStateSetField4245(s32 value);
void GameStateSetField424C50(u32 first, u32 second);
void GameStateGetField424C50(u32 *first,u32 *second);
u32 GameStateGetField424C(void);
u32 GameStateGetField4250(void);
void GameStateSetField4265(u32 index,s32 value);
s32 GameStateGetField4265(u32 index);
void GameStateSetField425A(s32 value);
s32 GameStateGetField425A(void);
void GameStateSetField425B(s32 value);
s32 GameStateGetField425B(void);
void GameStateSetField4258(s32 value);
s32 GameStateGetField4258(void);
void GameStateSetField42BA(s32 value);
s32 GameStateGetField42BA(void);
void GameStateSetField42BC(s32 value);
s32 GameStateGetField42BC(void);
void GameStateSetField42C0(u32 value);
u32 GameStateGetField42C0(void);
void GameStateSetField42C4(s32 value);
s32 GameStateGetField42C4(void);
s32 GameStateGetField425C(u32 index);
void GameStateSetField425C(u32 index,s32 value);
s32 GameStateGetField4269(void);
void GameStateSetField4269(s32 value);
s32 BattlePartyFindDefaultIndex(s32 id);
/* Low halfword of BattlePartyFindDefaultIndex()'s -1 "not in the party". */
#define BATTLE_PARTY_NONE 0xFFFF
u8 *GameStateFindRecord35E0(s32 id);
void GameStateCopyRecord(s32 actor, s32 part, const s16 *values);
s32 BattlePartyGetDefaultId(s32 index);
bool32 GameStateHasField3880Value22(void);
void GameStateRecordSetField2(s32 id, s32 value);
void GameStateRecordAddField2(s32 id, s32 value);
s32 CountPmbDeckEntryCopies(s32 id);
u32 GameStateGetResourceCounter(void);
void GameStateAddResourceCounter(u32 value);
void GameStateShuffleActorPartValues(s16 *values);
s32 GameStateCountActorPartValue(s32 actor, s32 part, s32 value);

/*
 * One of the eight 84-byte party-member records at game state +0x35E0,
 * found by GameStateFindRecord35E0(). +0x0E holds the member's twenty
 * actor/part values (see GameStateCopyRecord()).
 */
struct PartyMemberRecord
{
    u8 value00;
    u8 unknown01;
    s16 value02;     /* current value; GameStateRecordSetField2() caps it */
    s16 value04;     /* ...at this limit */
    s16 value06;
    s16 value08;
    s16 value0A;
    s16 value0C;
    s16 values0E[20];
    s16 value36;
    u8 unknown38[5];
    u8 values3D[6];
    u8 unknown43[0x50 - 0x43];
    s16 definition;  /* gBattleCharacterDefinitions index */
    u8 unknown52[2];
};

void PartyMemberLoadDefinition(s32 id, s32 index);

#endif
