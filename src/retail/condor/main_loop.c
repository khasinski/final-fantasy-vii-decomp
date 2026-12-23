//! PSYQ=3.3
#include "condor.h"

// What the field scripts and this program tell each other, in the first bank of the save.
#define BANK1_CONDOR_STAGE 0xA9
#define BANK1_CONDOR_ALLIES 0xAA
#define BANK1_CONDOR_DEFEATED 0xAB
#define BANK1_CONDOR_WON 0xAC
#define BANK1_CONDOR_ENEMIES 0xAF
#define BANK1_CONDOR_UNIT_INIT 0xB3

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

    g_CondorMaxWait = 10;
    g_CondorBattleState = 1;
    save = &Savemap;
    g_CondorStageId = Savemap.memory_bank_1[BANK1_CONDOR_STAGE];
    if (g_CondorStageId >= 7) {
        g_CondorStageId = 0;
    }
    g_CondorResult = 0;
    g_CondorUnitInit = Savemap.memory_bank_1[BANK1_CONDOR_UNIT_INIT];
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
    save->memory_bank_1[BANK1_CONDOR_DEFEATED] = g_CondorEnemyWaveIdx - g_CondorEnemyCount;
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
        g_CondorUploadIconId = 12;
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

// The first line of the picture on the television.
#if defined(RETAIL_JP) || defined(RETAIL_USA) || defined(RETAIL_JP_INT)
#define CONDOR_SCREEN_TOP 8
#else
#define CONDOR_SCREEN_TOP 24
#endif

// Prepares everything for a battle. After a defeat only the rest of it can be played.
void CondorInitBattle(void) {
    s32 scale;
    s16 i;
    u16 page;
    u16 clut;

    if (g_CondorResult == 3) {
        g_CondorBattleState = 2;
    }
    g_CondorNextSpawnSec = 0;
    g_CondorUnusedTimer = 0;
    g_CondorFrameCount = 0;
    g_CondorAnimTick = 0;
    g_CondorFrameTimer = 0;
    g_CondorMinuteTimer = 0;
    g_CondorSpawnTimer = 0;
    g_CondorResult = 0;
    g_CondorOutcome = 0;
    g_CondorUnusedCount = 0;
    g_CondorWarningTimer = 0;
    g_CondorMessageTimer = 0;
    g_CondorSpeedStep = 2;
    g_CondorDyingActive = 0;
    g_CondorSpawnPending = 0;
    g_CondorColorQueueCount = 0;
    g_CondorBufDirty1 = 0;
    g_CondorBufDirty0 = 0;
    g_CondorNextPhase = 0;
    g_CondorPhase = 0;
    g_CondorRangeRadius = 0;
    g_CondorUploadHpFlag = 0;
    g_CondorUploadIconId = -1;
    g_CondorCursorHeld = 0;
    g_CondorEnemyWaveIdx = 0;
    g_CondorEnemyCount = 0;
    g_CondorAllyCount = 0;
    g_CondorPanelTiles = 0;
    g_CondorFlashTimer = 0;
    g_CondorFrontlinePct = 0;
    g_CondorViewAngle.vx = 0;
    g_CondorViewAngle.vy = 0;
    g_CondorViewAngle.vz = 0;
    g_CondorModelAngle.vx = 0;
    g_CondorModelAngle.vy = 0;
    g_CondorModelAngle.vz = 0;
    g_CondorBgTrans.vx = 0;
    g_CondorBgTrans.vy = 0;
    g_CondorBgTrans.vz = 0;
    g_CondorModelTrans.vx = 0;
    g_CondorModelTrans.vy = 0;
    g_CondorModelTrans.vz = 0x100;
    g_CondorPreviewAngle = 0;
    g_CondorPreviewTilt = 0;
    g_CondorIntroStep = 0;
    g_CondorEndFlag = 0;
    g_CondorPadPrev = 0;
    g_CondorPauseFlag = 0;
    g_CondorUnusedUnit = -1;
    g_CondorSelectedTarget = -1;
    g_CondorCurUnit = -1;
    g_CondorFlagC = 0;
    g_CondorMode = 0;
    g_CondorUnusedLight = 0x100;
    g_CondorSelectionScale = 0x100;
    g_CondorSelectionAngle = 0;
    g_CondorDebugTriIdx = 0;
    g_CondorUnusedFrame = 0;
    g_CondorRepeatTimer = 10;
    g_CondorUiState = 1;
    g_CondorBannerY = 96;
    g_CondorSubMode = 4;
    scale = g_CondorCurZ / (u16)g_CondorMaxWait;
    g_CondorViewScale.vx = scale;
    g_CondorViewScale.vy = scale;
    g_CondorViewScale.vz = scale;
    g_CondorUnusedStep = 0;
    g_CondorCanPlace = 0;
    g_CondorListTop = 0;
    g_CondorBlueTint = 0;
    for (i = 0; i < 32; i++) {
        g_CondorUnitSerials[i] = 1;
    }

    // Both halves of the screen are cleared once, the map covers them later.
    SetDefDrawEnv(&g_CondorBuffers[0].draw, 0, 0, 0x140, 0x1E0);
    g_CondorBuffers[0].draw.isbg = 1;
    setRGB0(&g_CondorBuffers[0].draw, 0, 0, 0);
    PutDrawEnv(&g_CondorBuffers[0].draw);
    DrawSync(0);
    SetDefDrawEnv(&g_CondorBuffers[1].draw, 0, 0, 0x140, 0x1E0);
    g_CondorBuffers[1].draw.isbg = 1;
    setRGB0(&g_CondorBuffers[1].draw, 0, 0, 0);
    PutDrawEnv(&g_CondorBuffers[1].draw);
    DrawSync(0);
    g_CondorBuffers[0].draw.isbg = 0;
    g_CondorBuffers[1].draw.isbg = 0;
#if defined(RETAIL_JP) || defined(RETAIL_USA)
    SetDefDrawEnv(&g_CondorBuffers[0].draw, 0, 8, 0x140, 0xDC);
    SetDefDispEnv(&g_CondorBuffers[0].disp, 0, 0xF0, 0x140, 0xF0);
    SetDefDrawEnv(&g_CondorBuffers[1].draw, 0, 0xF8, 0x140, 0xDC);
    SetDefDispEnv(&g_CondorBuffers[1].disp, 0, 0, 0x140, 0xF0);
#else
    SetDefDispEnv(&g_CondorBuffers[0].disp, 0, 0xF0, 0x140, 0xF0);
    SetDefDispEnv(&g_CondorBuffers[1].disp, 0, 0, 0x140, 0xF0);
    SetDefDrawEnv(&g_CondorBuffers[0].draw, 0, 8, 0x140, 0xDC);
    SetDefDrawEnv(&g_CondorBuffers[1].draw, 0, 0xF8, 0x140, 0xDC);
#endif
    setRECT(&g_CondorBuffers[0].disp.screen, 0, CONDOR_SCREEN_TOP, 0x100, 0xD8);
    setRECT(&g_CondorBuffers[1].disp.screen, 0, CONDOR_SCREEN_TOP, 0x100, 0xD8);

    page = GetTPage(0, 0, 0x3C0, 0);
    clut = GetClut(0x3C0, 0xF0);
    g_CondorDrawBuf = &g_CondorBuffers[1];
    CondorInitBufPrims(&g_CondorBuffers[0], page, clut, 0);
    CondorInitBufPrims(&g_CondorBuffers[1], page, clut, 1);
    CondorSpawnInitialAllies();
    CondorInitPanels();
    CondorInitMarkers();
    if (g_CondorDrawBuf == &g_CondorBuffers[0]) {
        g_CondorDrawBuf = &g_CondorBuffers[1];
        g_CondorBufIdx = 1;
    } else {
        g_CondorDrawBuf = &g_CondorBuffers[0];
        g_CondorBufIdx = 0;
    }
    ClearOTagR(g_CondorDrawBuf->ot, 0x1000);
    SetDispMask(1);
    if (g_CondorBattleState == 1) {
        g_CondorUploadIconId = 12;
    } else {
        g_CondorUploadIconId = 1;
    }
}
