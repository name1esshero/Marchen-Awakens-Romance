/* Accessors for the 84-byte records at map-generation state +0x35E0 and for
 * the small s16 table at +0x3894.  GameStateFindRecord35E0() resolves a
 * record by its signed 16-bit id.  The stored counters saturate at 999,
 * which the original code expresses as "greater than 998" on the signed
 * 16-bit value. */
#include "gba/types.h"

#include "game_state.h"
#include "game_tables.h"
#include "random.h"
#include "rom_section.h"
#include "runtime_leaf.h"

extern u8 gIwramBase[];
extern u8 gMapGenerationRootOffset[];
extern u8 *sub_08056E3C(s32 a,s32 b,s32 c);
extern void CpuCopy(void *destination, const void *source, u32 size);
extern s32 sub_08056918(s32 id);
extern s32 GameStateGetEntry2768(s32 id);
extern s32 sub_080568D8(s32 entry, s32 deckId);

#define GAME_STATE_BASE ({ \
    void **root=(void **)(gIwramBase+(u32)gMapGenerationRootOffset); \
    (u8 *)*root; \
})

#define FIXED_POINT_ONE (1 << 16)
#define GAME_STATE_PARTY_IDS_OFFSET 0x3880
#define GAME_STATE_PARTY_SPECIAL_ID 22

/**
 * @brief Find an ID in the default eight-member battle-party table.
 * @param id Signed party-member ID.
 * @return The table index, or -1 when the ID is absent.
 */
AT("00055EC8") s32 BattlePartyFindDefaultIndex(s32 id)
{
    s32 target;
    s32 result;
    s32 index;
    s32 fixedIndex;
    const s16 *entry;
    s32 nextIndex;

    target = (s16)id;
    index = 0;
    fixedIndex = FIXED_POINT_ONE;
    entry = gBattlePartyDefaults;
    do
    {
        if (*entry == target)
        {
            result = index;
            goto done;
        }
        nextIndex = fixedIndex;
        fixedIndex += FIXED_POINT_ONE;
        entry++;
        index = nextIndex >> 16;
    } while (index <= BATTLE_PARTY_DEFAULT_COUNT - 1);
    result = -1;
done:
    return result;
}
AT("00055EC8") const u8 BattlePartyFindDefaultIndexTail[2] = {0};

/**
 * @brief Test whether runtime field 0x3880 contains party-member ID 22.
 * @return TRUE when the ID is present in one of the eight entries.
 */
AT("00055F00") bool32 GameStateHasField3880Value22(void)
{
    bool32 result;
    s32 fixedIndex;
    s32 offset;
    u8 *state;
    const s16 *entry;
    s32 nextIndex;

    state = gMapGenerationRoot;
    fixedIndex = FIXED_POINT_ONE;
    offset = GAME_STATE_PARTY_IDS_OFFSET;
    entry = (const s16 *)(state + offset);
    do
    {
        if (*entry == GAME_STATE_PARTY_SPECIAL_ID)
        {
            result = TRUE;
            goto done;
        }
        nextIndex = fixedIndex;
        fixedIndex += FIXED_POINT_ONE;
        entry++;
    } while ((nextIndex >> 16) <= BATTLE_PARTY_DEFAULT_COUNT - 1);
    result = FALSE;
done:
    return result;
}

/**
 * @brief Read one signed ID from the default battle-party table.
 * @param index Signed table index.
 * @return The party-member ID at index.
 */
AT("00055F38") s32 BattlePartyGetDefaultId(s32 index)
{
    const u8 *table;

    index = (s32)((u32)index << 16);
    table = (const u8 *)gBattlePartyDefaults;
    index >>= 15;
    return *(s16 *)(table + index);
}

/**
 * @brief Resolve one of the eight 84-byte records at +0x35E0 by deck/party id.
 * @param id Signed deck/party identifier accepted by BattlePartyFindDefaultIndex().
 * @return The record, or (u8 *)-1 when the id has no default-party slot.
 */
AT("00055F4C") u8 *GameStateFindRecord35E0(s32 id)
{
    s16 index = BattlePartyFindDefaultIndex((s16)id);
    void **root;
    u32 offset;

    if (index != -1) {
        root = (void **)(gIwramBase + (u32)gMapGenerationRootOffset);
        offset = (u32)index * 84 + 0x35E0;
        return (u8 *)*root + offset;
    }
    return (u8 *)(s32)index;
}

#define GAME_STATE_RECORD_FIELD2_OFFSET 2
#define GAME_STATE_RECORD_FIELD4_OFFSET 4
#define RECORD_FIELD_MAX 998
#define RECORD_FIELD_LIMIT 999

/**
 * @brief Set record field 2, clamping it to the signed limit in field 4.
 * @param id Signed record identifier.
 * @param value New field value.
 */
AT("00055F88") void GameStateRecordSetField2(s32 id, s32 value)
{
    u8 *record;
    s32 narrowedValue;
    u16 storedValue;
    u16 limit;

    narrowedValue = value;
    id = (s16)id;
    narrowedValue = (s16)narrowedValue;
    record = GameStateFindRecord35E0(id);
    storedValue = narrowedValue;
    *(u16 *)(record + GAME_STATE_RECORD_FIELD2_OFFSET) = storedValue;
    limit = *(u16 *)(record + GAME_STATE_RECORD_FIELD4_OFFSET);
    if ((s16)storedValue >= *(s16 *)(record + GAME_STATE_RECORD_FIELD4_OFFSET))
    {
        *(u16 *)(record + GAME_STATE_RECORD_FIELD2_OFFSET) = limit;
    }
}
AT("00055F88") const u8 GameStateRecordSetField2Tail[2] = {0};

/**
 * @brief Add to record field 2, clamping it to the signed limit in field 4.
 * @param id Signed record identifier.
 * @param value Amount to add.
 */
AT("00055FB8") void GameStateRecordAddField2(s32 id, s32 value)
{
    u8 *record;
    s32 narrowedValue;
    u16 storedValue;
    u16 limit;

    narrowedValue = value;
    id = (s16)id;
    narrowedValue = (s16)narrowedValue;
    record = GameStateFindRecord35E0(id);
    narrowedValue += *(u16 *)(record + GAME_STATE_RECORD_FIELD2_OFFSET);
    *(u16 *)(record + GAME_STATE_RECORD_FIELD2_OFFSET) = narrowedValue;
    storedValue = narrowedValue;
    limit = *(u16 *)(record + GAME_STATE_RECORD_FIELD4_OFFSET);
    if ((s16)storedValue >= *(s16 *)(record + GAME_STATE_RECORD_FIELD4_OFFSET))
    {
        *(u16 *)(record + GAME_STATE_RECORD_FIELD2_OFFSET) = limit;
    }
}
AT("00055FB8") const u8 GameStateRecordAddField2Tail[2] = {0};

#define GAME_STATE_RESOURCE_COUNTER_OFFSET 0x38BC
#define GAME_STATE_RESOURCE_COUNTER_MAX 999999

struct GameStateResourceCounter
{
 u8 padding[GAME_STATE_RESOURCE_COUNTER_OFFSET];
 u32 value;
};

/** Read the six-digit resource counter, repairing an out-of-range value. */
AT("00056290") u32 GameStateGetResourceCounter(void)
{
    u32 offset;
    u8 *state;
    u8 **root;
    u32 *counter;
    u8 *iwram;
    u32 rootOffset;

    iwram = gIwramBase;
    rootOffset = GAME_STATE_ROOT_IWRAM_OFFSET;
    root = (u8 **)(iwram + rootOffset);
    state = *root;
    offset = GAME_STATE_RESOURCE_COUNTER_OFFSET;
    counter = (u32 *)(state + offset);
    if (*counter > GAME_STATE_RESOURCE_COUNTER_MAX - 1)
        *counter = GAME_STATE_RESOURCE_COUNTER_MAX;
    return *(u32 *)(*root + offset);
}

/** Add to the six-digit resource counter and clamp unsigned overflow. */
AT("000562C8") void GameStateAddResourceCounter(u32 value)
{
    u32 *root;
    struct GameStateResourceCounter *state;

    root = (u32 *)(gIwramBase + (u32)gMapGenerationRootOffset);
    /* PRET_PTR_INT_OK: operation=read runtime-object address from shared word storage; evidence=ROM reloads the root word at 080562DC after a u32 field store; typed=the root and counter must share a u32 alias class to model that possible overlap */
    ((struct GameStateResourceCounter *)*root)->value += value;
    state = (struct GameStateResourceCounter *)*root;
    if (state->value >= GAME_STATE_RESOURCE_COUNTER_MAX)
        state->value = GAME_STATE_RESOURCE_COUNTER_MAX;
}

/* Record field 4 is the ceiling the field-2 accumulator clamps against;
 * field 6 is a second independent counter with the same 999 ceiling. */
#define RECORD_SET_CLAMPED(address,name,field) \
 AT(address) void name(s32 id,s32 value) \
 { \
  u8 *record; \
  s32 v; \
  u16 stored; \
  v=value; \
  id=(s16)id; \
  v=(s16)v; \
  record=GameStateFindRecord35E0(id); \
  stored=v; \
  *(u16 *)(record+(field))=stored; \
  if ((s16)stored>RECORD_FIELD_MAX) \
  { \
   stored=RECORD_FIELD_LIMIT; \
   *(u16 *)(record+(field))=stored; \
  } \
 }

RECORD_SET_CLAMPED("00055FE8",GameStateRecordSetField4,4)
/* Nothing in the decoded ROM reaches this entry point; its signature is the
 * one proved by the byte-identical sibling above. */
RECORD_SET_CLAMPED("0005601C",GameStateRecordSetField6,6)

/** Game state record add field6 using the recovered runtime layout. */
AT("00056050") void GameStateRecordAddField6(s32 id,s32 value)
{
 u8 *record;
 s32 v;
 u16 stored;
 v=value;
 id=(s16)id;
 v=(s16)v;
 record=GameStateFindRecord35E0(id);
 v+=*(u16 *)(record+6);
 *(u16 *)(record+6)=v;
 if ((s16)v>RECORD_FIELD_MAX)
 {
  stored=RECORD_FIELD_LIMIT;
  *(u16 *)(record+6)=stored;
 }
}

/* state+0x3894 holds s16 entries in 12-byte rows of six. */
#define TABLE_3894_ROW_SIZE 12
#define TABLE_3894_GROUP 3

/** Game state set entry3894 using the recovered runtime layout. */
AT("000560C4") void GameStateSetEntry3894(s32 row,s32 group,s32 slot,s32 value)
{
 u8 *iwram;
 u32 offset;
 u8 *base;
 s32 index;
 iwram=gIwramBase;
 offset=(u32)gMapGenerationRootOffset;
 base=*(u8 **)(iwram+offset);
 index=(group*TABLE_3894_GROUP+slot)*2;
 index+=row*TABLE_3894_ROW_SIZE;
 base+=0x3894;
 base+=index;
 *(u16 *)base=value;
}

/** Game state get entry3894 using the recovered runtime layout. */
AT("000560F8") s32 GameStateGetEntry3894(s32 row,s32 group,s32 slot)
{
 u8 *iwram;
 u32 offset;
 u8 *base;
 s32 index;
 iwram=gIwramBase;
 offset=(u32)gMapGenerationRootOffset;
 base=*(u8 **)(iwram+offset);
 index=(group*TABLE_3894_GROUP+slot)*2;
 index+=row*TABLE_3894_ROW_SIZE;
 base+=0x3894;
 base+=index;
 return *(s16 *)base;
}

/** Copy twenty values into an actor/part entry of the record table reached
 * by sub_08056E3C. */
AT("00056CD0") void GameStateCopyRecord(s32 a,s32 b,const s16 *values)
{
 u8 *entry;
 s32 x;
 s32 y;
 x=a;
 y=b;
 x=(s16)x;
 y=(s16)y;
 entry=sub_08056E3C(0,x,y);
 CpuCopy(entry,values,40);
}

/** Sums the two per-id contributions and saturates at 99. */
AT("00056984") s32 GameStateGetEntry2768Total(s32 id)
{
 s32 v;
 s32 total;
 v=id;
 v=(s16)v;
 total=(s16)sub_08056918(v);
 total=(s16)(total+GameStateGetEntry2768(v));
 if (total>98)
  total=99;
 return total;
}

#define PMB_DECK_ENTRY_COUNT_LIMIT 98
#define PMB_DECK_ENTRY_COUNT_OVERFLOW 99

/**
 * @brief Count one PMB entry across the saved total and all default decks.
 *
 * A result above 98 is represented by the sentinel 99. The fixed-point loop
 * counter is the same 16.16 counter convention used by adjacent game-state
 * routines; the deck pointer itself advances by one signed halfword.
 */
AT("000569B0") s32 CountPmbDeckEntryCopies(s32 id)
{
 s32 entry;
 s32 total;
 s32 fixedIndex;
 const s16 *deck;
 s32 index;

 entry=(s16)id;
 total=(s16)GameStateGetEntry2768(entry);
 fixedIndex=FIXED_POINT_ONE;
 deck=gBattlePartyDefaults;
 do
 {
  total=(s16)(total+sub_080568D8(entry,*deck));
  index=fixedIndex;
  fixedIndex+=FIXED_POINT_ONE;
  deck++;
 } while ((index>>16)<=(s32)ARRAY_COUNT(gBattlePartyDefaults)-1);
 if (total>PMB_DECK_ENTRY_COUNT_LIMIT)
  total=PMB_DECK_ENTRY_COUNT_OVERFLOW;
 return total;
}

/* state+0x423C points at the actor/part array the runtime also reaches
 * through gSecondaryRuntime; the strides are the same 1672/104 pair. */
#define ACTOR_RECORD_SIZE 1672
#define PART_RECORD_SIZE 104
#define ACTOR_PART_VALUE_COUNT 20

/** Randomize the twenty values in an actor/part record in place. */
AT("00056CF8")
void GameStateShuffleActorPartValues(s16 *values)
{
    s16 shuffled[ACTOR_PART_VALUE_COUNT];
    u16 remaining = ACTOR_PART_VALUE_COUNT;
    u16 *pool;

    CpuCopy(shuffled, values, sizeof(shuffled));
    pool = RandomPoolInitialize(0, &remaining);
    if (remaining != 0) {
        u16 *count = &remaining;
        s16 *output = values;

        do {
            s32 index = (s16)RandomPoolTake(pool, count);

            *output++ = shuffled[index];
        } while (*count != 0);
    }
    HeapFreeDefault(pool);
}
AT("00056CF8") const u8 GameStateShuffleActorPartValuesTail[2] = {0, 0};

/** Count occurrences of a value in one actor/part record's value array. */
AT("0000997C")
s32 GameStateCountActorPartValue(s32 actorArg, s32 partArg, s32 value)
{
    s32 actor = actorArg;
    s32 part = partArg;
    s32 count = 0;
    s32 i;
    s16 *values;

    actor = (s16)actor;
    part = (s16)part;
    values = (s16 *)sub_08056E3C(0, actor, part);
    for (i = ACTOR_PART_VALUE_COUNT - 1; i >= 0; i--, values++) {
        if (*values == value)
            count++;
    }
    return count;
}
AT("0000997C") const u8 GameStateCountActorPartValueTail[2] = {0, 0};

/** Game state get part field64 c using the recovered runtime layout. */
AT("00056DFC") s32 GameStateGetPartField64C(s16 actorArg,s16 partArg)
{
 u8 *base;
 s32 actor;
 s32 part;
 actor=actorArg;
 part=partArg;
 base=*(u8 **)(GAME_STATE_BASE+0x423C);
 part*=PART_RECORD_SIZE;
 actor*=ACTOR_RECORD_SIZE;
 part+=actor;
 base+=part;
 base+=0x64C;
 return *(s16 *)base;
}
