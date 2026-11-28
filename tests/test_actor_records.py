"""Exercise the actor and party-member record loaders in runtime_objects.c."""
from pathlib import Path
import re
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / 'src/runtime_objects.c'


def extract_function(name):
    text = SOURCE.read_text()
    match = re.search(r'^AT\("[0-9A-F]+"\)[^\n]*\b' + name + r'\(', text, re.M)
    end = text.index('\n}\n', match.start()) + 3
    return text[match.start():end]


PROGRAM = r'''
#include <assert.h>
#include <string.h>

const struct BattleCharacterDefinition gBattleCharacterDefinitions[BATTLE_CHARACTER_DEFINITION_COUNT] = {
    [5] = {
        .baseStats = {10, 20, 30, 40, 50, 60, 70, 80, 90, 100},
        .identity = {[6] = 0x77},
    },
};
static struct ActorRecord actorRecord;
static struct ActorPartRecord partRecord;
static struct PartyMemberRecord members[8];
static s16 slotValues[20];
static int resets, shuffles, loadedId = -1;
static u32 gotActor, gotPart;

void *RuntimeGetActorRecord(u32 actor, u32 part) { gotActor = actor; gotPart = part; return &actorRecord; }
void *RuntimeGetActorPartRecord(u32 actor, u32 part) { return &partRecord; }
s32 BattlePartyFindDefaultIndex(s32 id) { return (id >= 1 && id <= 9) ? id - 1 : -1; }
u8 *GameStateFindRecord35E0(s32 id) { return (u8 *)&members[id - 1]; }
void GameStateCopyRecord(s32 actor, s32 part, const s16 *values) { memcpy(slotValues, values, sizeof(slotValues)); }
void sub_08056D4C(s32 a, s32 b, s32 c) { resets++; }
u8 *sub_08056E3C(s32 a, s32 b, s32 c) { return (u8 *)slotValues; }
void GameStateShuffleActorPartValues(s16 *values) { assert(values == slotValues); shuffles++; }
void sub_080069B0(s32 id) { loadedId = id; }
void CpuCopy(void *destination, const void *source, u32 size) { memcpy(destination, source, size); }

int main(void)
{
    struct PartyMemberRecord *member = &members[2];
    int i;

    /* Party member 3 (index 2) loads definition 5. */
    PartyMemberLoadDefinition(3, 5);
    assert(member->value02 == 10 && member->value04 == 10);
    assert(member->value06 == 20 && member->value08 == 20);
    assert(member->value0A == 30 && member->value0C == 40);
    assert(member->value00 == 0x77 && member->definition == 5);
    assert(member->values3D[0] == 50 && member->values3D[5] == 100);
    assert(member->value36 == 2 && loadedId == 3);

    /* Ids outside the default party are ignored. */
    loadedId = -1;
    PartyMemberLoadDefinition(12, 5);
    assert(loadedId == -1);

    /* Putting the member into an actor slot copies, resets and shuffles its
     * values, then mirrors its fields into the actor record. */
    for (i = 0; i < 20; i++)
        member->values0E[i] = i;
    RuntimeActorLoadPartyMember(1, 2, 3);
    assert(slotValues[19] == 19 && resets == 1 && shuffles == 1);
    assert(gotActor == 1 && gotPart == 2);
    assert(actorRecord.value4A == 10 && actorRecord.value4C == 10);
    assert(actorRecord.value54 == 40 && actorRecord.value56 == 0x77);
    assert(actorRecord.value58 == 5);
    assert(actorRecord.data5C[1] == 50 && actorRecord.data5C[6] == 100);

    /* Loading straight from the definition gives the same record. */
    memset(&actorRecord, 0, sizeof(actorRecord));
    RuntimeActorLoadDefinition(0, 0, 5);
    assert(actorRecord.value4E == 20 && actorRecord.value50 == 20);
    assert(actorRecord.value56 == 0x77 && actorRecord.value58 == 5);
    assert(actorRecord.data5C[0] == 0 && actorRecord.data5C[3] == 70);

    /* The per-part record supplies values, two names and a byte block. */
    partRecord.value04 = 4;
    partRecord.value08 = 8;
    partRecord.value0C = 12;
    partRecord.value10 = 16;
    partRecord.value14 = 20;
    partRecord.value18 = 24;
    strcpy(partRecord.name1C, "A");
    strcpy(partRecord.name1E, "B");
    for (i = 0; i < 8; i++)
        partRecord.data20[i] = 0xA0 + i;
    RuntimeActorLoadPartRecord(0, 1);
    assert(actorRecord.value4A == 8 && actorRecord.value4C == 12);
    assert(actorRecord.value52 == 16 && actorRecord.value54 == 20);
    assert(actorRecord.value56 == 4 && actorRecord.value58 == 24);
    assert(strcmp(actorRecord.name43, "A") == 0 && strcmp(actorRecord.name45, "B") == 0);
    assert(actorRecord.data5C[0] == 0xA0 && actorRecord.data5C[7] == 0xA7);
    return 0;
}
'''


class ActorRecordTests(unittest.TestCase):
    def test_record_layouts(self):
        body = '\n'.join([
            '#include "gba/types.h"',
            '#include "battle_character.h"',
            '#include "game_state.h"',
            '#include "runtime_objects.h"',
            '#include <stddef.h>',
            '_Static_assert(sizeof(struct ActorRecord) == 168, "actor record");',
            '_Static_assert(sizeof(struct ActorPartRecord) == 104, "part record");',
            '_Static_assert(sizeof(struct PartyMemberRecord) == 84, "member record");',
            '_Static_assert(offsetof(struct ActorRecord, value4A) == 0x4A, "4A");',
            '_Static_assert(offsetof(struct ActorRecord, data5C) == 0x5C, "5C");',
            '_Static_assert(offsetof(struct PartyMemberRecord, value36) == 0x36, "36");',
            '_Static_assert(offsetof(struct PartyMemberRecord, values3D) == 0x3D, "3D");',
            '_Static_assert(offsetof(struct PartyMemberRecord, definition) == 0x50, "50");',
            '_Static_assert(offsetof(struct ActorPartRecord, data20) == 0x20, "20");',
            'extern char *strcpy(char *, const char *);',
            'void CpuCopy(void *destination, const void *source, u32 size);',
            'void sub_080069B0(s32 id);',
            'void sub_08056D4C(s32, s32, s32);',
            'u8 *sub_08056E3C(s32 a, s32 b, s32 c);',
        ] + [extract_function(name) for name in (
            'RuntimeActorLoadPartRecord', 'PartyMemberLoadDefinition',
            'RuntimeActorLoadPartyMember', 'RuntimeActorLoadDefinition')])
        with tempfile.TemporaryDirectory() as temp:
            folder = Path(temp)
            (folder / 'test.c').write_text(body + PROGRAM)
            exe = folder / 'test'
            subprocess.run(['gcc', '-O2', '-D', 'AT(x)=', '-I' + str(ROOT / 'include'),
                            str(folder / 'test.c'), '-o', str(exe)], check=True)
            result = subprocess.run([str(exe)], capture_output=True, text=True)
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)


if __name__ == '__main__':
    unittest.main()
