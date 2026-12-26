//! PSYQ=3.3 CC1=2.7.2
#include "menu/menu.h"
#include "menu/levelup.h"

static void LoadLevelUpRow(LevelUpRow* p, SavePartyMember* c);
static void StoreLevelUpRow(LevelUpRow* p, SavePartyMember* c);
static void InitLevelUpRow(LevelUpRow* p);
static void GiveExp(LevelUpRow* p);
static s32 CalcTotalExp(LevelUpRow* p, s32 level);

// Brings a new member to the average level of the others, shifted by half of the
// character's own bias. An odd bias starts from level 1 up to the level the field
// script has set.
void JoinParty(SavePartyMember* member) {
    LevelUpRow row;
    s32 level = 0;
    s32 n = 0;
    s8 bias = 0;
    s32 i;
    s32 j;

    if (member->char_id < NUM_CHARACTERS) {
        bias = g_CharacterTable[member->char_id].startLevelBias;
    }
    for (i = 0; i < NUM_CHARACTERS; i++) {
        if ((Savemap.phs_visibility_mask >> i) & 1) {
            for (j = 0; j < NUM_CHARACTERS; j++) {
                if (Savemap.party[j].char_id == i) {
                    if (i != member->char_id) {
                        n++;
                        level += Savemap.party[j].level;
                    }
                    break;
                }
            }
        }
    }
    if (n == 0) {
        n = 1;
        level = member->level;
    }
    level /= n;
    if (bias & 1) {
        level = Savemap.memory_bank_1[BANK1_JOIN_LEVEL];
    } else {
        level += bias / 2;
    }
    if (level <= 0) {
        level = 1;
    }
    LoadLevelUpRow(&row, member);
    if (bias & 1) {
        row.expStart = 0;
        row.level = 1;
        for (i = 0; i < LEN(row.baseStat); i++) {
            row.baseStat[i] = 0;
        }
    }
    InitLevelUpRow(&row);
    row.expGain = CalcTotalExp(&row, level - 1);
    GiveExp(&row);
    StoreLevelUpRow(&row, member);
}

#include "../level_up.inc"
