/* Views of the secondary runtime's actor records and its 4-by-4 object table. */
#include "runtime_objects.h"
#include "battle_character.h"
#include "game_state.h"
#include "game_tables.h"
#include "runtime_accessors.h"
#include "runtime_buffers.h"
#include "sprite_engine.h"
#include "list.h"
#include "ncd.h"
#include "runtime_misc.h"
#include "runtime_state.h"
#include "rom_section.h"
extern u8 *gRuntimeObjectTable[];
#define OBJECT_TABLE gRuntimeObjectTable
#define RUNTIME_OBJECT(group,slot) OBJECT_TABLE[(group)*4+(slot)]

#define ACTOR_RECORD_SIZE 1672
#define FIELD_SCENE_BUFFER_SIZE 0x800
#define ACTOR_RECORD_HEADER_OFFSET 0x120
#define ACTOR_PART_RECORD_SIZE 168
#define ACTOR_PART_RECORDS_OFFSET 0x23C
#define RUNTIME_LISTS_OFFSET 0x80
#define RUNTIME_LIST_STRIDE 12
#define RUNTIME_LIST_POINTERS_OFFSET 0xB0
#define BATTLE_ACTOR_STATE_ACTOR_ID_OFFSET 360
#define BATTLE_ACTOR_STATE_PART_ID_OFFSET 361
#define ACTOR_RECORD_HEADER_FIRST_FLAG_OFFSET 0
#define ACTOR_RECORD_HEADER_SECOND_FLAG_OFFSET 1
#define ACTOR_RECORD_HEADER_ACTIVE_OFFSET 18

extern void sub_08016BA4(void *state);
extern char *strcpy(char *, const char *);
extern void CpuCopy(void *destination, const void *source, u32 size);
extern void CpuFill(void *destination, u32 size, u32 value);
extern void sub_08009F44(s32 value);
extern void sub_080238CC(s32 actor, s32 a, s32 x, s32 y, s32 value, s32 b);
extern void sub_080069B0(s32 id);
extern void sub_08056D4C(s32, s32, s32);
extern u8 *sub_08056E3C(s32 a, s32 b, s32 c);

/** Initialize an actor state, then clear the live record's header flags. */
AT("00016B6C") void ResetBattleActorRuntimeHeader(u8 *state)
{
    u8 *record = RuntimeGetActorRecord(
        (s8)state[BATTLE_ACTOR_STATE_ACTOR_ID_OFFSET],
        (s8)state[BATTLE_ACTOR_STATE_PART_ID_OFFSET]);

    sub_08016BA4(state);
    record[ACTOR_RECORD_HEADER_FIRST_FLAG_OFFSET] = 0;
    record[ACTOR_RECORD_HEADER_SECOND_FLAG_OFFSET] = 0;
    record[ACTOR_RECORD_HEADER_ACTIVE_OFFSET] = 0;
}

/** Copy an object's primary character hit box into caller-owned storage. */
AT("0000A6EC")
void RuntimeObjectCopyPrimaryHitBounds(u32 group, u32 slot,
                                       struct HitBounds *destination)
{
    u8 *object = RUNTIME_OBJECT(group, slot);
    const struct BattleCharacterDefinition *definition =
        RuntimeGetBattleCharacterDefinition(*(s16 *)(object + 88));
    const struct HitBounds *bounds = &definition->bounds[0];

    destination->left = bounds->left;
    destination->top = bounds->top;
    destination->right = bounds->right;
    destination->bottom = bounds->bottom;
}

/** Copy an object's secondary character hit box into caller-owned storage. */
AT("0000A724")
void RuntimeObjectCopySecondaryHitBounds(u32 group, u32 slot,
                                         struct HitBounds *destination)
{
    u8 *object = RUNTIME_OBJECT(group, slot);
    const struct BattleCharacterDefinition *definition =
        RuntimeGetBattleCharacterDefinition(*(s16 *)(object + 88));
    const struct HitBounds *bounds = &definition->bounds[1];

    destination->left = bounds->left;
    destination->top = bounds->top;
    destination->right = bounds->right;
    destination->bottom = bounds->bottom;
}

/** Release the sprite allocation owned by every entry in a runtime list.
 * The list links occupy the first eight bytes of each entry, immediately
 * followed by its NCD sprite.  The caller resets the list separately. */
AT("00008BE4") void RuntimeReleaseListSpriteAllocations(u32 slot)
{
    u8 **root = &gSecondaryRuntime;
    u8 *base = *root;
    u32 listOffset;
    ListNode *node;

    listOffset = slot * RUNTIME_LIST_STRIDE;
    base += RUNTIME_LISTS_OFFSET;
    base += listOffset;
    node = ((List *)base)->head;

    while (node != NULL) {
        NcdRuntimeSpriteReleaseAllocation((struct NcdSprite *)(node + 1));
        node = node->next;
    }
}

/** Reset one of the secondary runtime's four list slots and its owner. */
AT("00008A44") void RuntimeResetListSlot(u32 slot)
{
    u8 **root = &gSecondaryRuntime;
    u32 listOffset = slot * RUNTIME_LIST_STRIDE;
    u8 *base;

    listOffset += RUNTIME_LISTS_OFFSET;
    ListInit((List *)(*root + listOffset));
    base = *root;
    slot *= sizeof(void *);
    base += RUNTIME_LIST_POINTERS_OFFSET;
    base += slot;
    *(void **)base = NULL;
}

/* This expanded address calculation is shared by the paired actor-part
 * accessors below. Its statement order reproduces the original agbcc code. */
#define ACTOR_PART_RECORD_SETUP() \
    u8 **root = &gSecondaryRuntime; \
    u32 actorOffset = actor * ACTOR_RECORD_SIZE; \
    u8 *record; \
    u32 partOffset; \
    actorOffset += ACTOR_RECORD_HEADER_OFFSET; \
    record = *root + actorOffset; \
    partOffset = part * ACTOR_PART_RECORD_SIZE; \
    partOffset += ACTOR_PART_RECORDS_OFFSET; \
    record += partOffset

/** @return The secondary runtime's +0xEA0 pointer field. See
 * RuntimeSetPointerEA0(). */
AT("0000A0E8") void *RuntimeGetPointerEA0(void) { return *(void **)(gSecondaryRuntime+0xEA0); }
/** Set the secondary runtime's +0xEA0 pointer field. */
AT("0000A0FC") void RuntimeSetPointerEA0(void *v) { *(void **)(gSecondaryRuntime+0xEA0)=v; }
/** Set the secondary runtime's three adjacent byte fields at +0xE48,
 * +0xE49, and +0xE4A in one call. See the individual per-field
 * accessors below. */
AT("0000A110") void RuntimeSetFieldsE48ToE4A(s32 a,s32 b,s32 c)
{
 gSecondaryRuntime[0xE48]=a;
 gSecondaryRuntime[0xE49]=b;
 gSecondaryRuntime[0xE4A]=c;
}
/** Set the secondary runtime's +0xE48 byte field. */
AT("0000A140") void RuntimeSetFieldE48(s32 v) { gSecondaryRuntime[0xE48]=v; }
/** @return The secondary runtime's +0xE48 byte field, sign-extended. */
AT("0000A154") s32 RuntimeGetFieldE48(void) { return *(s8 *)(gSecondaryRuntime+0xE48); }
/** Set the secondary runtime's +0xE49 byte field. */
AT("0000A16C") void RuntimeSetFieldE49(s32 v) { gSecondaryRuntime[0xE49]=v; }
/** @return The secondary runtime's +0xE49 byte field, sign-extended. */
AT("0000A180") s32 RuntimeGetFieldE49(void) { return *(s8 *)(gSecondaryRuntime+0xE49); }
/** Set the secondary runtime's +0xE4A byte field. */
AT("0000A198") void RuntimeSetFieldE4A(s32 v) { gSecondaryRuntime[0xE4A]=v; }
/** @return The secondary runtime's +0xE4A byte field, sign-extended. */
AT("0000A1AC") s32 RuntimeGetFieldE4A(void) { return *(s8 *)(gSecondaryRuntime+0xE4A); }
/** @return One of an actor's per-part records (168-byte stride, based at
 * +0x23C within the actor's 1672-byte block). See RuntimeGetActorPartRecord()
 * for the other, 104-byte-stride table on the same actor. */
AT("0000A1C4") void *RuntimeGetActorRecord(u32 actor,u32 part)
{
 u8 **root=&gSecondaryRuntime;
 u32 actorOffset=actor*1672;
 u8 *base;
 u32 partOffset;
 actorOffset+=0x120;
 base=*root+actorOffset;
 partOffset=part*168;
 partOffset+=0x23C;
 return base+partOffset;
}

/** Store two integer coordinates as 16.16 values in an actor-part record. */
AT("0000A3B8")
void RuntimeActorPartSetFixed18And1C(u32 actor, u32 part, s32 first, s32 second)
{
    ACTOR_PART_RECORD_SETUP();

    *(u32 *)(record + 0x18) = first << 16;
    *(u32 *)(record + 0x1C) = second << 16;
}

/** Store two integer coordinates as 16.16 values in the record's second
 * coordinate pair. */
AT("0000A484")
void RuntimeActorPartSetFixed20And24(u32 actor, u32 part, s32 first, s32 second)
{
    ACTOR_PART_RECORD_SETUP();

    *(u32 *)(record + 0x20) = first << 16;
    *(u32 *)(record + 0x24) = second << 16;
}

/** Read the integer halves of the 16.16 coordinates at actor-part offsets
 * +0x20 and +0x24 (the signed halfwords at +0x22 and +0x26). */
AT("0000A4B8")
void RuntimeActorPartGetFixed20And24(u32 actor, u32 part, s16 *first, s16 *second)
{
    s32 value;
    ACTOR_PART_RECORD_SETUP();

    value = *(s16 *)(record + 0x22);
    *first = value;
    value = *(s16 *)(record + 0x26);
    *second = value;
}

/** Store the raw 32-bit values at actor-part offsets +0x18 and +0x1C. */
AT("0000A550")
void RuntimeActorPartSetWords18And1C(u32 actor, u32 part, u32 first, u32 second)
{
    ACTOR_PART_RECORD_SETUP();

    *(u32 *)(record + 0x18) = first;
    *(u32 *)(record + 0x1C) = second;
}

/** Read the raw 32-bit values at actor-part offsets +0x18 and +0x1C. */
AT("0000A580")
void RuntimeActorPartGetWords18And1C(u32 actor, u32 part, u32 *first, u32 *second)
{
    ACTOR_PART_RECORD_SETUP();

    *first = *(u32 *)(record + 0x18);
    *second = *(u32 *)(record + 0x1C);
}

/** Store the raw 32-bit values at actor-part offsets +0x20 and +0x24. */
AT("0000A604")
void RuntimeActorPartSetWords20And24(u32 actor, u32 part, u32 first, u32 second)
{
    ACTOR_PART_RECORD_SETUP();

    *(u32 *)(record + 0x20) = first;
    *(u32 *)(record + 0x24) = second;
}

/** Read the raw 32-bit values at actor-part offsets +0x20 and +0x24. */
AT("0000A634")
void RuntimeActorPartGetWords20And24(u32 actor, u32 part, u32 *first, u32 *second)
{
    ACTOR_PART_RECORD_SETUP();

    *first = *(u32 *)(record + 0x20);
    *second = *(u32 *)(record + 0x24);
}
/** The same actor record's other per-part table: stride 104 rather than 168,
 * based at +0x4DC. Callers treat each entry as a party slot. */
AT("000083B8") void *RuntimeGetActorPartRecord(u32 actor,u32 part)
{
 u8 **root=&gSecondaryRuntime;
 u32 actorOffset=actor*1672;
 u8 *base;
 u32 partOffset;
 actorOffset+=0x120;
 base=*root+actorOffset;
 partOffset=part*104;
 partOffset+=0x4DC;
 return base+partOffset;
}

/** Load an actor record's values, two short names, and an 8-byte block from
 * the matching per-part record. */
AT("000085E8") void RuntimeActorLoadPartRecord(u32 actor, u32 part)
{
    struct ActorPartRecord *partRecord = RuntimeGetActorPartRecord(actor, part);
    struct ActorRecord *record = RuntimeGetActorRecord(actor, part);

    record->value4A = partRecord->value08;
    record->value4C = partRecord->value0C;
    record->value52 = partRecord->value10;
    record->value54 = partRecord->value14;
    record->value56 = partRecord->value04;
    record->value58 = partRecord->value18;
    strcpy(record->name43, partRecord->name1C);
    strcpy(record->name45, partRecord->name1E);
    CpuCopy(record->data5C, partRecord->data20, sizeof(record->data5C));
}

/**
 * @brief Reset a party member's values from a character definition.
 *
 * Both halves of each current/limit pair start at the definition's value.
 * Members 1, 3 and 9 also get a fixed value at +0x36.
 * @param id Party member id; ignored when it is not in the default party.
 * @param index gBattleCharacterDefinitions index.
 */
AT("00008740") void PartyMemberLoadDefinition(s32 id, s32 index)
{
    struct PartyMemberRecord *record;
    const struct BattleCharacterDefinition *table;
    const struct BattleCharacterDefinition *definition;
    s16 memberId = id;

    if ((u16)BattlePartyFindDefaultIndex(memberId) == BATTLE_PARTY_NONE)
        return;
    record = (struct PartyMemberRecord *)GameStateFindRecord35E0(memberId);
    table = gBattleCharacterDefinitions;
    definition = &table[index];
    record->value02 = definition->baseStats[0];
    record->value04 = definition->baseStats[0];
    record->value06 = definition->baseStats[1];
    record->value08 = definition->baseStats[1];
    record->value0A = definition->baseStats[2];
    record->value0C = definition->baseStats[3];
    record->value00 = definition->identity[6];
    record->definition = index;
    record->values3D[0] = definition->baseStats[4];
    record->values3D[1] = definition->baseStats[5];
    record->values3D[2] = definition->baseStats[6];
    record->values3D[3] = definition->baseStats[7];
    record->values3D[4] = definition->baseStats[8];
    record->values3D[5] = definition->baseStats[9];
    sub_080069B0(id);
    switch (id)
    {
    case 1:
        record->value36 = 1;
        break;
    case 3:
        record->value36 = 2;
        break;
    case 9:
        record->value36 = 23;
        break;
    }
}

/**
 * @brief Put a party member into an actor slot.
 *
 * Copies the member's twenty values into the slot's value array, resets the
 * slot (sub_08056D4C), shuffles the copy, then loads the actor record's
 * values from the member.
 */
AT("000087EC") void RuntimeActorLoadPartyMember(s32 actor, s32 part, s32 id)
{
    struct PartyMemberRecord *member;
    struct ActorRecord *record;
    s16 memberId = id;

    if ((u16)BattlePartyFindDefaultIndex(memberId) == BATTLE_PARTY_NONE)
        return;
    member = (struct PartyMemberRecord *)GameStateFindRecord35E0(memberId);
    GameStateCopyRecord((s16)actor, (s16)part, member->values0E);
    sub_08056D4C(0, (s16)actor, (s16)part);
    GameStateShuffleActorPartValues((s16 *)sub_08056E3C(0, (s16)actor, (s16)part));
    record = RuntimeGetActorRecord(actor, part);
    record->value4A = member->value02;
    record->value4C = member->value04;
    record->value4E = member->value06;
    record->value50 = member->value08;
    record->value52 = member->value0A;
    record->value54 = member->value0C;
    record->value56 = member->value00;
    record->value58 = member->definition;
    record->data5C[1] = member->values3D[0];
    record->data5C[2] = member->values3D[1];
    record->data5C[3] = member->values3D[2];
    record->data5C[4] = member->values3D[3];
    record->data5C[5] = member->values3D[4];
    record->data5C[6] = member->values3D[5];
}

/** Load an actor record's values straight from a character definition, as
 * PartyMemberLoadDefinition() and RuntimeActorLoadPartyMember() would. */
AT("000088E0") void RuntimeActorLoadDefinition(u32 actor, u32 part, s32 index)
{
    struct ActorRecord *record = RuntimeGetActorRecord(actor, part);
    const struct BattleCharacterDefinition *table = gBattleCharacterDefinitions;
    const struct BattleCharacterDefinition *definition = &table[index];

    record->value4A = definition->baseStats[0];
    record->value4C = definition->baseStats[0];
    record->value4E = definition->baseStats[1];
    record->value50 = definition->baseStats[1];
    record->value52 = definition->baseStats[2];
    record->value54 = definition->baseStats[3];
    record->value56 = definition->identity[6];
    record->value58 = index;
    record->data5C[1] = definition->baseStats[4];
    record->data5C[2] = definition->baseStats[5];
    record->data5C[3] = definition->baseStats[6];
    record->data5C[4] = definition->baseStats[7];
    record->data5C[5] = definition->baseStats[8];
    record->data5C[6] = definition->baseStats[9];
}

/**
 * @brief Set up a battle (script command BtlStart); ScriptNativeBattleEnd()
 * undoes it.
 *
 * Switches the runtime into mode 1, loads both battle presets into
 * sprite-runtime blocks 30 and 31, gives every part of actors 0 and 1 the
 * value 5 at +0x656, clears the two 2 KiB IWRAM buffers, and clears the
 * refresh bit of records 2 and 3 at game state +0x1190.
 */
AT("00008968") void StartBattle(void)
{
    s32 part;

    RuntimeSetModeE4B(1);
    RuntimeUpdateFiveParts(1, 0);
    RuntimeReleaseListSpriteAllocations(2);
    RuntimeResetListSlot(2);
    RuntimeSetFlagC0(2, 1);
    GameStateSetField4254(1);
    RuntimeSetFieldEB2(1);
    SpriteEngineSetFlag20C(14, 1);
    CpuCopy(RuntimeGetBlock6120(30, 0), gBattleRuntimePresetB, sizeof(gBattleRuntimePresetB));
    RuntimeSetFieldEB3(1);
    SpriteEngineSetFlag20C(15, 1);
    CpuCopy(RuntimeGetBlock6120(31, 0), gBattleRuntimePresetA, sizeof(gBattleRuntimePresetA));
    for (part = 0; part <= 3; part++)
    {
        RuntimePartSetField656(0, part, 5);
        RuntimePartSetField656(1, part, 5);
    }
    CpuFill((void *)IwramGetPointer2860(2), FIELD_SCENE_BUFFER_SIZE, 0);
    CpuFill((void *)IwramGetPointer2860(3), FIELD_SCENE_BUFFER_SIZE, 0);
    ((struct Record1190Flags *)GameStateGetRecord1190(2))->refresh = FALSE;
    ((struct Record1190Flags *)GameStateGetRecord1190(3))->refresh = FALSE;
    sub_08009F44(1);
    RuntimeActorSetField340(1, 0);
}

/**
 * @brief Raise an actor's +0x4A value by @p amount, capped at its +0x4C
 * limit, and show the change.
 *
 * The pair is the record's first current/limit pair, loaded from
 * BattleCharacterDefinition.baseStats[0] (listed first among the "HP and
 * combat parameters"). In a link session only the local player's actor is
 * changed; there, a change of zero also sets +0x42 to 2.
 */
AT("00016878") void RuntimeActorRecover(u32 actor, u32 part, s32 amount)
{
    struct ActorRecord *record;
    s32 old;
    s32 gained;

    if (GameStateGetField425A() && (u8)SioGetPlayerId() != actor)
        return;
    record = RuntimeGetActorRecord(actor, part);
    old = record->value4A;
    record->value4A += amount;
    if (record->value4A > record->value4C)
        record->value4A = record->value4C;
    gained = record->value4A - old;
    if (GameStateGetField425A() && gained == 0)
        record->value42 = 2;
    sub_080238CC(actor, 0, record->fixed18 >> 16, record->fixed1C >> 16, gained, 0);
}
AT("00016878") const u8 RuntimeActorRecoverTail[2] = {0};

#define GET_S8(address,name,field) \
 AT(address) s32 name(u32 group,u32 slot) { u8 **table=OBJECT_TABLE; return *(s8 *)(table[group*4+slot]+(field)); }
#define SET_FLAG(address,name,field) \
 AT(address) void name(u32 group,u32 slot,s32 enabled) { u8 **table=OBJECT_TABLE; u8 *object=table[group*4+slot]; object[field]=!!enabled; }

GET_S8("0000A1E8",RuntimeObjectGetField00,0x00)
GET_S8("0000A200",RuntimeObjectGetField01,0x01)
GET_S8("0000A218",RuntimeObjectGetField02,0x02)
GET_S8("0000A230",RuntimeObjectGetField03,0x03)
GET_S8("0000A248",RuntimeObjectGetField04,0x04)
GET_S8("0000A260",RuntimeObjectGetField05,0x05)
GET_S8("0000A278",RuntimeObjectGetField0A,0x0A)
GET_S8("0000A290",RuntimeObjectGetField09,0x09)
SET_FLAG("0000A2A8",RuntimeObjectSetFlag00,0x00)
SET_FLAG("0000A2C4",RuntimeObjectSetFlag01,0x01)
SET_FLAG("0000A2E0",RuntimeObjectSetFlag02,0x02)
SET_FLAG("0000A2FC",RuntimeObjectSetFlag03,0x03)
SET_FLAG("0000A318",RuntimeObjectSetFlag04,0x04)
SET_FLAG("0000A334",RuntimeObjectSetFlag05,0x05)
SET_FLAG("0000A350",RuntimeObjectSetFlag0A,0x0A)
SET_FLAG("0000A36C",RuntimeObjectSetFlag09,0x09)
/** @return A runtime object's +0x48 s16 field. See
 * RuntimeObjectSetField48(). */
AT("0000A388") s32 RuntimeObjectGetField48(u32 group,u32 slot)
{
 u8 **table=OBJECT_TABLE;
 return *(s16 *)(table[group*4+slot]+0x48);
}

#define OBJECT_PTR() u8 **table=OBJECT_TABLE; u8 *object=table[group*4+slot]
#define SET_S16(address,name,field) AT(address) void name(u32 group,u32 slot,s32 value) { OBJECT_PTR(); *(s16 *)(object+(field))=value; }
#define GET_S16(address,name,field) AT(address) s32 name(u32 group,u32 slot) { u8 **table=OBJECT_TABLE; return *(s16 *)(table[group*4+slot]+(field)); }
#define SET_U32(address,name,field) AT(address) void name(u32 group,u32 slot,u32 value) { OBJECT_PTR(); *(u32 *)(object+(field))=value; }
#define GET_U32(address,name,field) AT(address) u32 name(u32 group,u32 slot) { u8 **table=OBJECT_TABLE; return *(u32 *)(table[group*4+slot]+(field)); }

SET_S16("0000A3A0",RuntimeObjectSetField48,0x48)
/** Set a runtime object's +0x18 field from an integer, storing it as a
 * 16.16 fixed-point value (shifted left 16 bits). Paired with
 * RuntimeObjectGetWord18()'s raw fixed-point reader. */
AT("0000A424") void RuntimeObjectSetFixed18(u32 group,u32 slot,s32 value) { OBJECT_PTR(); *(u32 *)(object+0x18)=value<<16; }
GET_S16("0000A43C",RuntimeObjectGetField1A,0x1A)
/** Set a runtime object's +0x1C field from an integer, storing it as a
 * 16.16 fixed-point value (shifted left 16 bits). Paired with
 * RuntimeObjectGetWord1C()'s raw fixed-point reader. */
AT("0000A454") void RuntimeObjectSetFixed1C(u32 group,u32 slot,s32 value) { OBJECT_PTR(); *(u32 *)(object+0x1C)=value<<16; }
GET_S16("0000A46C",RuntimeObjectGetField1E,0x1E)
/** Set a runtime object's +0x20 field from an integer, storing it as a
 * 16.16 fixed-point value (shifted left 16 bits). Paired with
 * RuntimeObjectGetWord20()'s raw fixed-point reader. */
AT("0000A4F0") void RuntimeObjectSetFixed20(u32 group,u32 slot,s32 value) { OBJECT_PTR(); *(u32 *)(object+0x20)=value<<16; }
GET_S16("0000A508",RuntimeObjectGetField22,0x22)
/** Set a runtime object's +0x24 field from an integer, storing it as a
 * 16.16 fixed-point value (shifted left 16 bits). Paired with
 * RuntimeObjectGetWord24()'s raw fixed-point reader. */
AT("0000A520") void RuntimeObjectSetFixed24(u32 group,u32 slot,s32 value) { OBJECT_PTR(); *(u32 *)(object+0x24)=value<<16; }
GET_S16("0000A538",RuntimeObjectGetField26,0x26)
SET_U32("0000A5B4",RuntimeObjectSetWord18,0x18)
GET_U32("0000A5C8",RuntimeObjectGetWord18,0x18)
SET_U32("0000A5DC",RuntimeObjectSetWord1C,0x1C)
GET_U32("0000A5F0",RuntimeObjectGetWord1C,0x1C)
SET_U32("0000A668",RuntimeObjectSetWord20,0x20)
GET_U32("0000A67C",RuntimeObjectGetWord20,0x20)
SET_U32("0000A690",RuntimeObjectSetWord24,0x24)
GET_U32("0000A6A4",RuntimeObjectGetWord24,0x24)
/** Set a runtime object's +0x36 byte field. See RuntimeObjectGetField36(). */
AT("0000A6B8") void RuntimeObjectSetField36(u32 group,u32 slot,s32 value) { OBJECT_PTR(); *(s8 *)(object+0x36)=value; }
GET_S8("0000A6D0",RuntimeObjectGetField36,0x36)
GET_S16("0000A75C",RuntimeObjectGetField3A,0x3A)
SET_S16("0000A774",RuntimeObjectSetField3A,0x3A)
GET_S16("0000A788",RuntimeObjectGetField3C,0x3C)
SET_S16("0000A7A0",RuntimeObjectSetField3C,0x3C)
GET_S16("0000A7B4",RuntimeObjectGetField3E,0x3E)
SET_S16("0000A7CC",RuntimeObjectSetField3E,0x3E)
GET_S16("0000A7E0",RuntimeObjectGetField40,0x40)
SET_S16("0000A7F8",RuntimeObjectSetField40,0x40)
GET_S8("0000A810",RuntimeObjectGetField39,0x39)
/** Set a runtime object's +0x39 byte field. See RuntimeObjectGetField39(). */
AT("0000A82C") void RuntimeObjectSetField39(u32 group,u32 slot,s32 value) { OBJECT_PTR(); *(s8 *)(object+0x39)=value; }
SET_S16("000097D0",RuntimeObjectSetField4A,0x4A)
GET_S16("000097E8",RuntimeObjectGetField4A,0x4A)
SET_S16("00009800",RuntimeObjectSetField4C,0x4C)
GET_S16("00009818",RuntimeObjectGetField4C,0x4C)
