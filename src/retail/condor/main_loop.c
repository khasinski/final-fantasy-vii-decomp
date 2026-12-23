//! PSYQ=3.3
#include "condor.h"

// What the field scripts and this program tell each other, in the first bank of the save.
#define BANK1_CONDOR_STAGE 0xA9
#define BANK1_CONDOR_ALLIES 0xAA
#define BANK1_CONDOR_DEFEATED 0xAB
#define BANK1_CONDOR_WON 0xAC
#define BANK1_CONDOR_ENEMIES 0xAF
#define BANK1_CONDOR_KIND_SET 0xB3

static inline u32 CondorAlign(u32 offset) {
    if (offset & 3) {
        offset &= ~3;
        offset += 4;
    }
    return offset;
}

// The file of sounds starts with the offsets of its parts, the first one is the music of the battle.
static inline void CondorPlayMusic(s32 index) {
    u32 offset;

    offset = CondorAlign(((u32*)CONDOR_SOUNDS)[index]);
    g_AkaoCmd.opcode = 0x10;
    g_CondorSoundParam1 = CONDOR_SOUNDS + offset;
}

static inline void CondorPlayBattleMusic(u8* file) {
    u32 offset;

    offset = CondorAlign(*(u32*)file);
    g_AkaoCmd.opcode = 0x10;
    g_CondorSoundParam1 = (s32)(file + offset);
}

static inline void CondorStopScreen(void) {
    DrawSync(0);
    g_AkaoCmd.opcode = 0xF0;
    AkaoExec();
    SetDispMask(0);
}

void CondorMainLoop(void) {
    s32 running;
    SaveWork* save;

    g_CondorScaleDivisor = 10;
    g_CondorBattleState = 1;
    save = &Savemap;
    g_CondorStageId = Savemap.memory_bank_1[BANK1_CONDOR_STAGE];
    if (g_CondorStageId >= 7) {
        g_CondorStageId = 0;
    }
    g_CondorResult = 0;
    g_CondorKindSet = Savemap.memory_bank_1[BANK1_CONDOR_KIND_SET];
    g_CondorFunds = Savemap.gil;

    CondorLoadStageAssets(160, 120, 1);
    CondorInitStageUnits();
    CondorInitBattle();
    CondorPlayMusic(3);
    AkaoExec();

    running = 1;
    while (running != 0) {
        CondorRunFrame(CondorPollInput(&g_CondorViewMatrix, &g_CondorMapMatrix));
        if (g_CondorResult >= 4) {
            running = 0;
        }
    }

    DrawSync(0);
    SetDispMask(0);

    save->memory_bank_1[BANK1_CONDOR_ALLIES] = g_CondorAllyCount;
    save->memory_bank_1[BANK1_CONDOR_ENEMIES] = g_CondorEnemyCount;
    save->memory_bank_1[BANK1_CONDOR_DEFEATED] = g_CondorEnemiesSent - g_CondorEnemyCount;
    save->memory_bank_1[BANK1_CONDOR_WON] = g_CondorResult == 4;
    save->gil = g_CondorFunds;
}

// Runs a frame, or what the input asked for instead.
void CondorRunFrame(s16 input) {
    s16 i;
    CondorUnit* unit;
    CondorSavedUnit* saved;
    u8* file;

    switch (input) {
    case 0:
        CondorUpdateFrame();
        break;
    case 1: // start over
        CondorStopScreen();
        while (InputReadPadsRaw() != 0) {
            VSync(0);
        }
        CondorInitBattle();
        if (g_CondorBattleState == 1) {
            u8* file = (u8*)CONDOR_SOUNDS;

            CondorPlayBattleMusic(file);
        } else {
            CondorPlayMusic(3);
        }
        AkaoExec();
        break;
    case 2: // the other half of the battle
        CondorStopScreen();
        if (g_CondorBattleState == 1) {
            g_CondorBattleState = 0;
        } else {
            g_CondorBattleState = 1;
        }
        CondorInitBattle();
        if (g_CondorBattleState == 1) {
            CondorPlayMusic(3);
        } else {
            u8* file = (u8*)CONDOR_SOUNDS;

            CondorPlayBattleMusic(file);
        }
        AkaoExec();
        g_CondorUploadTextId = 12;
        break;
    case 3: // the battle, with the units that were placed
        CondorStopScreen();
        unit = g_CondorUnits;
        saved = g_CondorSavedUnits;
        for (i = 0; i < 20; i++, unit++) {
            if (unit->flags != 0) {
                saved->x = unit->pos.vx;
                saved->y = 0x400 - unit->pos.vy;
                saved->type = unit->type;
                saved->dir = unit->dir;
                saved++;
            }
        }
        saved->x = -1;
        file = (u8*)CONDOR_SOUNDS;
        CondorPlayBattleMusic(file);
        AkaoExec();
        CondorInitBattle();
        CondorPlayBattleMusic(file);
        AkaoExec();
        break;
    default:
        DrawSync(0);
        g_AkaoCmd.opcode = 0xF0;
        AkaoExec();
        break;
    }

    DrawSync(0);
}
