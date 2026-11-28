#ifndef RUNTIME_OBJECTS_H
#define RUNTIME_OBJECTS_H
#include "gba/types.h"

void ResetBattleActorRuntimeHeader(u8 *state);

struct HitBounds;
void RuntimeObjectCopyPrimaryHitBounds(u32 group, u32 slot,
                                       struct HitBounds *destination);
void RuntimeObjectCopySecondaryHitBounds(u32 group, u32 slot,
                                         struct HitBounds *destination);

void *RuntimeGetPointerEA0(void);
void RuntimeResetListSlot(u32 slot);
void RuntimeReleaseListSpriteAllocations(u32 slot);
void RuntimeSetPointerEA0(void *value);
void RuntimeSetFieldsE48ToE4A(s32 first,s32 second,s32 third);
void RuntimeSetFieldE48(s32 value);
s32 RuntimeGetFieldE48(void);
void RuntimeSetFieldE49(s32 value);
s32 RuntimeGetFieldE49(void);
void RuntimeSetFieldE4A(s32 value);
s32 RuntimeGetFieldE4A(void);
void *RuntimeGetActorRecord(u32 actor,u32 part);
void *RuntimeGetActorPartRecord(u32 actor, u32 part);
void RuntimeActorPartSetFixed18And1C(u32 actor, u32 part, s32 first, s32 second);
void RuntimeActorPartSetFixed20And24(u32 actor, u32 part, s32 first, s32 second);
void RuntimeActorPartGetFixed20And24(u32 actor, u32 part, s16 *first, s16 *second);
void RuntimeActorPartSetWords18And1C(u32 actor, u32 part, u32 first, u32 second);
void RuntimeActorPartGetWords18And1C(u32 actor, u32 part, u32 *first, u32 *second);
void RuntimeActorPartSetWords20And24(u32 actor, u32 part, u32 first, u32 second);
void RuntimeActorPartGetWords20And24(u32 actor, u32 part, u32 *first, u32 *second);

s32 RuntimeObjectGetField00(u32 group,u32 slot);
s32 RuntimeObjectGetField01(u32 group,u32 slot);
s32 RuntimeObjectGetField02(u32 group,u32 slot);
s32 RuntimeObjectGetField03(u32 group,u32 slot);
s32 RuntimeObjectGetField04(u32 group,u32 slot);
s32 RuntimeObjectGetField05(u32 group,u32 slot);
s32 RuntimeObjectGetField0A(u32 group,u32 slot);
s32 RuntimeObjectGetField09(u32 group,u32 slot);
void RuntimeObjectSetFlag00(u32 group,u32 slot,s32 enabled);
void RuntimeObjectSetFlag01(u32 group,u32 slot,s32 enabled);
void RuntimeObjectSetFlag02(u32 group,u32 slot,s32 enabled);
void RuntimeObjectSetFlag03(u32 group,u32 slot,s32 enabled);
void RuntimeObjectSetFlag04(u32 group,u32 slot,s32 enabled);
void RuntimeObjectSetFlag05(u32 group,u32 slot,s32 enabled);
void RuntimeObjectSetFlag0A(u32 group,u32 slot,s32 enabled);
void RuntimeObjectSetFlag09(u32 group,u32 slot,s32 enabled);
s32 RuntimeObjectGetField48(u32 group,u32 slot);
void RuntimeObjectSetField48(u32 group,u32 slot,s32 value);
void RuntimeObjectSetFixed18(u32 group,u32 slot,s32 value);
s32 RuntimeObjectGetField1A(u32 group,u32 slot);
void RuntimeObjectSetFixed1C(u32 group,u32 slot,s32 value);
s32 RuntimeObjectGetField1E(u32 group,u32 slot);
void RuntimeObjectSetFixed20(u32 group,u32 slot,s32 value);
s32 RuntimeObjectGetField22(u32 group,u32 slot);
void RuntimeObjectSetFixed24(u32 group,u32 slot,s32 value);
s32 RuntimeObjectGetField26(u32 group,u32 slot);
void RuntimeObjectSetWord18(u32 group,u32 slot,u32 value);
u32 RuntimeObjectGetWord18(u32 group,u32 slot);
void RuntimeObjectSetWord1C(u32 group,u32 slot,u32 value);
u32 RuntimeObjectGetWord1C(u32 group,u32 slot);
void RuntimeObjectSetWord20(u32 group,u32 slot,u32 value);
u32 RuntimeObjectGetWord20(u32 group,u32 slot);
void RuntimeObjectSetWord24(u32 group,u32 slot,u32 value);
u32 RuntimeObjectGetWord24(u32 group,u32 slot);
void RuntimeObjectSetField36(u32 group,u32 slot,s32 value);
s32 RuntimeObjectGetField36(u32 group,u32 slot);
s32 RuntimeObjectGetField3A(u32 group,u32 slot);
void RuntimeObjectSetField3A(u32 group,u32 slot,s32 value);
s32 RuntimeObjectGetField3C(u32 group,u32 slot);
void RuntimeObjectSetField3C(u32 group,u32 slot,s32 value);
s32 RuntimeObjectGetField3E(u32 group,u32 slot);
void RuntimeObjectSetField3E(u32 group,u32 slot,s32 value);
s32 RuntimeObjectGetField40(u32 group,u32 slot);
void RuntimeObjectSetField40(u32 group,u32 slot,s32 value);
s32 RuntimeObjectGetField39(u32 group,u32 slot);
void RuntimeObjectSetField39(u32 group,u32 slot,s32 value);
void RuntimeObjectSetField4A(u32 group,u32 slot,s32 value);
s32 RuntimeObjectGetField4A(u32 group,u32 slot);
void RuntimeObjectSetField4C(u32 group,u32 slot,s32 value);
s32 RuntimeObjectGetField4C(u32 group,u32 slot);
/*
 * One 168-byte actor/part record from RuntimeGetActorRecord(). Only the
 * span that the record loaders write is laid out; +0x4A..+0x58 mirror the
 * first six values of a party member, its id, and its definition index.
 */
struct ActorRecord
{
    u8 unknown00[3];
    u8 value03;
    u8 unknown04[0x14 - 0x04];
    s16 value14;     /* flag bits waited on by ActorFlagWaitTask() */
    u8 unknown16[2];
    s32 fixed18;     /* first coordinate pair, 16.16 fixed point */
    s32 fixed1C;
    s32 fixed20;     /* second coordinate pair, 16.16 fixed point */
    s32 fixed24;
    u8 unknown28[0x36 - 0x28];
    u8 value36;
    u8 value37;
    u8 value38;
    u8 unknown39[0x42 - 0x39];
    u8 value42;
    char name43[2];
    char name45[2];
    u8 unknown47[3];
    s16 value4A;
    s16 value4C;
    s16 value4E;
    s16 value50;
    s16 value52;
    s16 value54;
    s16 value56;
    s16 value58;
    u8 unknown5A[2];
    u8 data5C[8];
    u8 unknown64[168 - 0x64];
};

/*
 * One 104-byte per-part record from RuntimeGetActorPartRecord(), used as a
 * battle-party slot by the script commands.
 */
struct ActorPartRecord
{
    s32 id;
    s32 value04;
    s32 value08;
    s32 value0C;
    s32 value10;
    s32 value14;
    s32 value18;
    char name1C[2];
    char name1E[2];
    u8 data20[8];
    u8 unknown28[104 - 0x28];
};

void RuntimeActorLoadPartRecord(u32 actor, u32 part);
void RuntimeActorLoadPartyMember(s32 actor, s32 part, s32 id);
void RuntimeActorLoadDefinition(u32 actor, u32 part, s32 index);
void StartBattle(void);
void RuntimeActorRecover(u32 actor, u32 part, s32 amount);

#endif
