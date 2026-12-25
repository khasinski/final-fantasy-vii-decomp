//! PSYQ=3.3 CC1=2.6.3 COMM=true
#include "battle/battle_menu.h"
#include <psxsdk/inline_o.h>
#include <libetc.h>
#include "disc_files.h"

#define ENEMY_FILE(actor) g_BattleModelFiles[g_BattleEnemyModelFiles.enemies[(actor) - START_ENEMY].modelIndex]
extern s32 g_BattleStartFlag;

void BattleEnemyPlayInitAnims(void);
static void BattleResetDisplay(void);
// Defined further down
static void BattleLoadSecondEnemy(void);
static void BattleLoadThirdPlayer(void);
static void BattleLoadFirstWeapon(void);
static void BattleLoadSecondWeapon(void);
static void BattleLoadThirdWeapon(void);
static void BattleLoadSeffects(void);
static void BattleSetupEnemyModelFiles(void);
static void BattleInitStageTransforms(void);
static void BattlePlayerModelsUpdateBonesPos(void);
static void BattleEnemyModelsUpdateBonesPosClut(void);
static void BattleModelFadeOutTick(void);
static void BattleModelFadeInTick(void);
static void BattleInitModelsAnimAndColor(void);
static void BattleQueue1UpdateTargMasks(void);
static void BattleUpdateIdleAnims(void);
static void BattleAddSemiTransMode(s32 abr);
static void BattleUpdateScene(void);
static void BattleCheckEnd(void);
static void BattleProcessEffectEvents(void);
static void BattleUpdatePartyAnims(void);
static void BattleUpdateEnemyAnims(void);
static void BattleUpdateScreenPositions(void);
static void BattleDrawStage(void);
static void BattleDrawParty(void);
static void BattleDrawEnemies(void);
static void BattleDrawWeapon(s16 actor);
static void BattleModelSetTexturePages(s16 actor, s16 page);
static void BattleLoadStageTexture(void);
static void BattleUpdateCameraMatrix(BattleModelSub* view, MATRIX* camera, SVECTOR* cameraPos, SVECTOR* cameraTarget);
static void BattleCheckPrimOverflow(void);
s32 BattleMovementRegister(void (*callback)(void));

u16 g_BattleVictoryPending;
BattleActionQueueEntry g_BattleActionQueue[32];
u8 g_BattlePhase;
// not used: the tables below hold the same files
s32 g_BattleFiles[17][2] = {
    {DISC_FILE(BATDAT_STAGE4_LZS)},
    {DISC_FILE(BATDAT_STAGE3_LZS)},
    {DISC_FILE(BATDAT_STAGE5_LZS)},
    {DISC_FILE(BATDAT_HOUND_LZS)},
    {DISC_FILE(BATDAT_HEI_LZS)},
    {DISC_FILE(BATDAT_HEI2_LZS)},
    {DISC_FILE(BATDAT_SWI_LZS)},
    {DISC_FILE(BATDAT_SENTOUIN_LZS)},
    {DISC_FILE(BATDAT_DEEN_LZS)},
    {DISC_FILE(BATDAT_HEADG_LZS)},
    {DISC_FILE(BATDAT_CLOUD_LZS)},
    {DISC_FILE(BATDAT_BARRETT_LZS)},
    {DISC_FILE(BATDAT_EARITH_LZS)},
    {DISC_FILE(BATDAT_SWORD_LZS)},
    {DISC_FILE(BATDAT_GUN_LZS)},
    {DISC_FILE(BATDAT_ROD_LZS)},
    {DISC_FILE(BATDAT_SEFFECT_LZS)},
};
s32 g_BattleStageFiles[6] = {
    DISC_FILE(BATDAT_STAGE4_LZS),
    DISC_FILE(BATDAT_STAGE3_LZS),
    DISC_FILE(BATDAT_STAGE5_LZS),
};
s32 g_BattlePlayerFiles[6] = {
    DISC_FILE(BATDAT_CLOUD_LZS),
    DISC_FILE(BATDAT_BARRETT_LZS),
    DISC_FILE(BATDAT_EARITH_LZS),
};
s32 g_BattleWeaponFiles[6] = {
    DISC_FILE(BATDAT_SWORD_LZS),
    DISC_FILE(BATDAT_GUN_LZS),
    DISC_FILE(BATDAT_ROD_LZS),
};
s32 g_BattleEnemyFiles[14] = {
    DISC_FILE(BATDAT_HOUND_LZS),
    DISC_FILE(BATDAT_HEI_LZS),
    DISC_FILE(BATDAT_HEI2_LZS),
    DISC_FILE(BATDAT_SWI_LZS),
    DISC_FILE(BATDAT_SENTOUIN_LZS),
    DISC_FILE(BATDAT_DEEN_LZS),
    DISC_FILE(BATDAT_HEADG_LZS),
};
ShortVectorXYZ g_BattlePartyPositions[NUM_PARTY] = {
    {-1800, 0, 1700},
    {0, 0, 1700},
    {1800, 0, 1700},
};
SVECTOR g_BattleOrigin = {0, 0, 0, 0};
VECTOR g_BattleCameraUp = {0, -4096, 0, 0};
VECTOR g_BattleWorldScale = {4096, 4096, 4096, 0};
static DR_MODE* g_BattlePrimEnd0;
static DR_MODE* g_BattlePrimEnd1;
ColorFade g_BattleStageTint;
u8 g_BattleActorsReady;
BattleEnemyModelFiles g_BattleEnemyModelFiles;
u8 g_BattleVictoryHandled;
BattleModelSub g_BattleStageBones[1];
s32 g_BattleStageDrawnPolyCount;
u8 g_BattleCameraVariant;
u8 g_BattleActionTargetCount;
s32 g_BattleStagePolyCount;
u8 g_BattleStageType;
BattleTargetEffectSettings g_BattleTargetEffects[45];
u8 g_BattleGraphReset;
BattleModelFile g_BattleModelFiles[NUM_PARTY + NUM_ENEMY_TYPES];
MATRIX g_BattleCameraMatrix;
s32 g_BattleStartFlag;
u8 g_BattleMultiTarget;
u16 g_BattlePresentMaskCopy;
u16 g_BattleLimitReadyMaskCopy;
u8 g_BattleRenderCounter;
ShortVectorXYZ g_BattleEffectModelStartPos;
DB* g_cDb;
u8 g_BattleCdromBusy;
BattleModel g_BattleModels[NUM_BATTLE_ACTOR];
s32 g_BattleFrameScanlines;
u8 g_BattleQueue1Index;
BattleStageFile g_BattleStage;
s8 g_BattleLoadVsyncMode;
u8 g_BattleScreenFadeActive;
u8 g_BattleIdleAnimIds[NUM_PARTY];
ShortVectorXYZ g_BattleHomePositions[NUM_BATTLE_UNIT];
u8 g_BattleTargetSlots[NUM_BATTLE_UNIT];
BattleWeaponFile g_BattlePlayerWeaponData[NUM_PARTY];
u8 g_BattleLoadStep;

// Loads the models and starts the battle
void BattleNormalStartSeq(void) {
    s32 i;

    g_cDb = &g_db;
    g_BattleStartFlag = 0;
    g_dbIndex = 0;
    BattleLoadStage();
    BattleInitStage();
    BattleResetDisplay();
    BattleResetState();
    while (g_VSyncRenderMode != VSYNC_RENDER_NONE) {
    }
    VSync(0);
    SetDispMask(0);
    ResetGraph(1);
    BattleStartMenu();
    VSync(0);
    SetDispMask(1);
    while (1) {
        switch (g_BattlePhase) {
        case BATTLE_PHASE_LOAD_ENEMIES:
            BattleQueue1CameraInit();
            BattleUpdateRender();
            BattleLoadFirstEnemy();
            BattleDetachedRegister(BattleOpeningBandsTick);
            g_BattlePhase = BATTLE_PHASE_WAIT_ENEMIES;
            break;
        case BATTLE_PHASE_WAIT_ENEMIES:
            BattleUpdateRender();
            if (g_BattleEnemyModelFiles.count == g_BattleLoadStep && g_BattleCdromBusy == 0) {
                BattleLoadFirstPlayer();
                BattleParseEnemyModels();
                g_BattlePhase = BATTLE_PHASE_INIT_ENEMIES;
            }
            break;
        case BATTLE_PHASE_INIT_ENEMIES:
            BattleUpdateRender();
            BattleEnemyInitBonesAndAnims();
            for (i = START_ENEMY; i < g_BattleEnemyModelFiles.enemyCount + START_ENEMY; i++) {
                g_BattleModels[i].animControlFlags |= ANIM_CTRL_FADE_IN;
            }
            g_BattlePhase = BATTLE_PHASE_WAIT_PLAYERS;
            break;
        case BATTLE_PHASE_WAIT_PLAYERS:
            BattleUpdateRender();
            if (g_BattleLoadStep == 6 && g_BattleCdromBusy == 0) {
                BattlePlayersInitBonesAndAnims();
                g_BattlePhase = BATTLE_PHASE_INTRO;
                g_BattleModels[0].animControlFlags |= ANIM_CTRL_FADE_IN;
                g_BattleModels[1].animControlFlags |= ANIM_CTRL_FADE_IN;
                g_BattleModels[2].animControlFlags |= ANIM_CTRL_FADE_IN;
            }
            break;
        case BATTLE_PHASE_INTRO:
            BattleUpdateRender();
            g_BattlePhase = BATTLE_PHASE_RUNNING;
            break;
        default:
            return;
        }
    }
}

// Runs the first frames of the enemies' animations, so that they don't all move in step
void BattleEnemyPlayInitAnims(void) {
    s32 actor;
    s32 steps;
    s32 i;

    steps = 4;
    for (actor = START_ENEMY + 1; actor < g_BattleEnemyModelFiles.enemyCount + START_ENEMY; actor++) {
        for (i = 0; i < steps; i++) {
            BattleExecuteUnitAnimScript(actor, ENEMY_FILE(actor).header.settings.enemy->animScripts,
                                        ENEMY_FILE(actor).header.animations, &ENEMY_FILE(actor));
        }
        steps += 4;
    }
}

static void BattleResetDisplay(void) { BattleInitDisplay(320, 240, 512, 0, 0, 0); }

void BattleStartMenu(void) {
    g_BattleLoadVsyncMode = 4;
    BattleSetVsyncMode(4);
    BattleMenuInit();
    BattleMenuWidgetOpen(-1, -1, WIDGET_STATUS);
    g_VSyncRenderMode = VSYNC_RENDER_BATTLE;
}

static void BattleLoadSeffectsFinish(void) { BattleSetLoadTimToVram(BATTLE_LOAD_BUFFER, 0, 0, 0); }

void BattleLoadStage(void) {
    BattleSetupEnemyModelFiles();
    switch (g_BattleData.activeEncounter.stageID) {
    case 0:
        g_BattleStageType = STAGE_TYPE_MOVING;
        break;
    case 1:
        g_BattleStageType = STAGE_TYPE_NORMAL;
        break;
    case 2:
        g_BattleStageType = STAGE_TYPE_ELEVATOR;
        break;
    }
    SysCdromStartLoadLzs(g_BattleStageFiles[g_BattleData.activeEncounter.stageID * 2 + FILE_SECTOR],
                         g_BattleStageFiles[g_BattleData.activeEncounter.stageID * 2 + FILE_SIZE], BATTLE_LOAD_BUFFER,
                         NULL);
    while (SystemCdromReadChain()) {
    }
    BattleLoadStageTexture();
    memcpy(&g_BattleStage, BATTLE_LOAD_BUFFER, sizeof(g_BattleStage));
    DrawSync(0);
}

// The model files are read one after another. Each read's callback starts the next read.
void BattleLoadFirstEnemy(void) {
    s32 id = g_BattleData.activeEncounter.enemyModelIDs[0];

    SysCdromStartLoadLzs(g_BattleEnemyFiles[id * 2 + FILE_SECTOR], g_BattleEnemyFiles[id * 2 + FILE_SIZE],
                         (u_long*)&g_BattleModelFiles[ENEMY_MODEL_FILE], BattleLoadSecondEnemy);
    g_BattleLoadStep = 1;
}

static void BattleLoadThirdEnemy(void) {
    if (g_BattleEnemyModelFiles.count >= 3) {
        SysCdromStartLoadLzs(g_BattleEnemyFiles[g_BattleData.activeEncounter.enemyModelIDs[2] * 2 + FILE_SECTOR],
                             g_BattleEnemyFiles[g_BattleData.activeEncounter.enemyModelIDs[2] * 2 + FILE_SIZE],
                             (u_long*)&g_BattleModelFiles[ENEMY_MODEL_FILE + 2], NULL);
        g_BattleLoadStep = 3;
    }
}

static void BattleLoadSecondEnemy(void) {
    s32 id;

    if (g_BattleEnemyModelFiles.count >= 2) {
        id = g_BattleData.activeEncounter.enemyModelIDs[1];
        SysCdromStartLoadLzs(g_BattleEnemyFiles[id * 2 + FILE_SECTOR], g_BattleEnemyFiles[id * 2 + FILE_SIZE],
                             (u_long*)&g_BattleModelFiles[ENEMY_MODEL_FILE + 1], BattleLoadThirdEnemy);
        g_BattleLoadStep = 2;
    }
}

static void BattleLoadSecondPlayer(void) {
    s32 id = g_BattleData.actors[1].charId;

    SysCdromStartLoadLzs(g_BattlePlayerFiles[id * 2 + FILE_SECTOR], g_BattlePlayerFiles[id * 2 + FILE_SIZE],
                         (u_long*)&g_BattleModelFiles[1], BattleLoadThirdPlayer);
    g_BattleLoadStep = 2;
}

static void BattleLoadThirdPlayer(void) {
    s32 id = g_BattleData.actors[2].charId;

    SysCdromStartLoadLzs(g_BattlePlayerFiles[id * 2 + FILE_SECTOR], g_BattlePlayerFiles[id * 2 + FILE_SIZE],
                         (u_long*)&g_BattleModelFiles[2], BattleLoadFirstWeapon);
    g_BattleLoadStep = 3;
}

static void BattleLoadFirstWeapon(void) {
    s32 id = g_BattleData.actors[0].charId;

    SysCdromStartLoadLzs(g_BattleWeaponFiles[id * 2 + FILE_SECTOR], g_BattleWeaponFiles[id * 2 + FILE_SIZE],
                         (u_long*)&g_BattlePlayerWeaponData[0], BattleLoadSecondWeapon);
    g_BattleLoadStep = 4;
}

static void BattleLoadSecondWeapon(void) {
    s32 id = g_BattleData.actors[1].charId;

    SysCdromStartLoadLzs(g_BattleWeaponFiles[id * 2 + FILE_SECTOR], g_BattleWeaponFiles[id * 2 + FILE_SIZE],
                         (u_long*)&g_BattlePlayerWeaponData[1], BattleLoadThirdWeapon);
    g_BattleLoadStep = 5;
}

static void BattleLoadThirdWeapon(void) {
    s32 id = g_BattleData.actors[2].charId;

    SysCdromStartLoadLzs(g_BattleWeaponFiles[id * 2 + FILE_SECTOR], g_BattleWeaponFiles[id * 2 + FILE_SIZE],
                         (u_long*)&g_BattlePlayerWeaponData[2], BattleLoadSeffects);
    g_BattleLoadStep = 6;
}

static void BattleLoadSeffects(void) {
    SysCdromStartLoadLzs(LBA_BATDAT_SEFFECT_LZS, SIZE_BATDAT_SEFFECT_LZS, BATTLE_LOAD_BUFFER, BattleLoadSeffectsFinish);
}

void BattleLoadFirstPlayer(void) {
    s32 id = g_BattleData.actors[0].charId;

    SysCdromStartLoadLzs(g_BattlePlayerFiles[id * 2 + FILE_SECTOR], g_BattlePlayerFiles[id * 2 + FILE_SIZE],
                         (u_long*)&g_BattleModelFiles[0], BattleLoadSecondPlayer);
    g_BattleLoadStep = 1;
}

void BattleInitStage(void) { BattleInitStageTransforms(); }

void BattleEnemyInitBonesAndAnims(void) {
    BattleEnemyModelsUpdateBonesPosClut();
    BattleEnemyPlayInitAnims();
}

void BattlePlayersInitBonesAndAnims(void) {
    BattlePlayerModelsUpdateBonesPos();
    BattleBuildPositionGrid();
}

void BattleResetState(void) {
    g_BattleActorsReady = 1;
    g_BattleCameraReturning = 1;
    g_BattlePhase = BATTLE_PHASE_LOAD_ENEMIES;
    g_BattleGraphReset = 0;
    g_BattleScreenFadeActive = 0;
    g_BattleCameraVariant = 0;
    g_BattleQueue1Index = 0;
    g_BattleActingSlot = 0;
    g_BattleCameraFocusSlot = 0;
    g_BattleMenuLocked = 0;
    g_BattleVictoryHandled = 0;
    g_BattleLimitReadyMaskCopy = 0;
    g_BattleModels[0].attackEffectId = 0;
    g_BattleActionQueue[0].cameraId = CAM_SCRIPT_OPENING;
    BattleCallbacksReset();
    BattleInitModelsAnimAndColor();
}

static void BattleSetupEnemyModelFiles(void) {
    s32 id;
    s32 i;

    g_BattleEnemyModelFiles.count = 0;
    for (i = 0; i < NUM_ENEMY_TYPES; i++) {
        id = g_BattleData.activeEncounter.enemyModelIDs[i];
        if (id != -1) {
            g_BattleEnemyModelFiles.modelIds[i] = id + 20;
            g_BattleEnemyModelFiles.count++;
        }
    }
    g_BattleEnemyModelFiles.enemyCount = 0;
    for (i = 0; i < NUM_ENEMY; i++) {
        id = g_BattleData.activeEncounter.formation[i].enemyTypeIndex;
        if (id != -1) {
            g_BattleEnemyModelFiles.enemies[i].modelIndex =
                g_BattleData.activeEncounter.formation[i].enemyTypeIndex + ENEMY_MODEL_FILE;
            g_BattleEnemyModelFiles.enemies[i].position.vx = g_BattleData.activeEncounter.formation[i].x;
            g_BattleEnemyModelFiles.enemies[i].position.vy = g_BattleData.activeEncounter.formation[i].y;
            g_BattleEnemyModelFiles.enemies[i].position.vz = g_BattleData.activeEncounter.formation[i].z;
            g_BattleEnemyModelFiles.enemyCount++;
        }
    }
}

static void BattleInitStageTransforms(void) {
    s32 i;

    BattleBoneSetParentMatrix(&g_BattleWorldView.m, g_BattleStageBones);
    g_BattleWorldView.trans.vz = 0;
    g_BattleWorldView.trans.vy = 0;
    g_BattleWorldView.trans.vx = 0;
    g_BattleWorldView.rot.vz = 0;
    g_BattleWorldView.rot.vy = 0;
    g_BattleWorldView.rot.vx = 0;
    g_BattleStageBones[0].rot.vz = 0;
    g_BattleStageBones[0].rot.vy = 0;
    g_BattleStageBones[0].rot.vx = 0;
    g_BattleStageBones[0].trans.vz = 0;
    g_BattleStageBones[0].trans.vy = 0;
    g_BattleStageBones[0].trans.vx = 0;
    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
        g_BattleModels[i].rootTrans.vx = g_BattleModels[i].rootTrans.vy = g_BattleModels[i].rootTrans.vz = 0;
    }
    g_BattleStageTint.color.r = 255;
    g_BattleStageTint.color.g = 255;
    g_BattleStageTint.color.b = 0;
    g_BattleStageTint.level = 0;
    g_BattleStageTint.color.cd = 31;
}

static void BattlePlayerModelsUpdateBonesPos(void) {
    s32 i;
    s32 j;
    s32 k;
    BattlePlayerModelSettings* settings;
    BattleModel* model;

    for (i = 0; i < NUM_PARTY; i++) {
        g_BattleModelFiles[i].header.settings.player =
            (BattlePlayerModelSettings*)((s32)g_BattleModelFiles[i].header.settings.player +
                                         (s32)&g_BattleModelFiles[i]);
    }
    for (k = 0; k < NUM_PARTY; k++) {
        settings = g_BattleModelFiles[k].header.settings.player;
        for (j = 0; j < NUM_PLAYER_ANIM_SCRIPTS; j++) {
            settings->animScripts[j] += (s32)g_BattleModelFiles[k].header.settings.player;
        }
    }
    for (i = 0; i < NUM_PARTY; i++) {
        BattleUnitInitBonesAndMatrixes(i, MODEL_FILE_PART(i, g_BattleModelFiles[i].header.skeletonOffset));
        BattleBoneSetParentMatrix(&g_BattleModels[i].rootMatrix, g_BattleWeaponModels[i].bones);
        BattleGetWeaponBoneNumAndInitBones(
            &g_BattleWeaponModels[i].numBones,
            (u16*)(g_BattlePlayerWeaponData[i].table.offsets[0] + (u32)&g_BattlePlayerWeaponData[i]), i);
        settings = g_BattleModelFiles[i].header.settings.player;
        g_BattleModels[i].deathType = settings->deathType;
        g_BattleModels[i].collisionRadius = settings->collisionRadius;
        g_BattleModels[i].shadowScaleX = settings->settings[0];
        g_BattleModels[i].shadowScaleZ = settings->settings[1];
        g_BattleModels[i].shadowOffsetZ = 0;
        g_BattleModels[i].modelId = settings->modelId;
        for (j = 0; j < LEN(settings->boneIndices); j++) {
            g_BattleModels[i].boneIndices[j] = settings->boneIndices[j];
        }
    }
    BattleModelSetTexturePages(0, 0);
    BattleModelSetTexturePages(1, 16);
    BattleModelSetTexturePages(2, 17);
    for (i = 0; i < NUM_PARTY; i++) {
        if (g_BattleData.actors[i].backRow & 1) {
            g_BattlePartyPositions[i].vz += BACK_ROW_DISTANCE;
        }
    }
    for (i = 0; i < NUM_PARTY; i++) {
        g_BattleHomePositions[i].vx = g_BattlePartyPositions[i].vx;
        g_BattleHomePositions[i].vy = g_BattlePartyPositions[i].vy;
        g_BattleHomePositions[i].vz = g_BattlePartyPositions[i].vz;
        model = &g_BattleModels[i];
        model->rootRot.vx = model->rootRot.vy = model->rootRot.vz = 0;
        g_BattleModels[i].defaultRotY = 0;
    }
    BattleSetLoadTimToVram(MODEL_FILE_TEXTURE(0), 0, 0, 0);
    BattleSetLoadTimToVram(MODEL_FILE_TEXTURE(1), 16, 0, 3);
    BattleSetLoadTimToVram(MODEL_FILE_TEXTURE(2), 17, 0, 6);
    BattleStoreUnitClut(MODEL_FILE_TEXTURE(0), 0);
    BattleStoreUnitClut(MODEL_FILE_TEXTURE(1), 1);
    BattleStoreUnitClut(MODEL_FILE_TEXTURE(2), 2);
    g_BattleModels[0].clutOffset = 0;
    g_BattleModels[1].clutOffset = 3 * CLUT_ROW;
    g_BattleModels[2].clutOffset = 6 * CLUT_ROW;
    BattleBoneSetParentMatrix(&g_BattleModels[0].rootMatrix, &g_BattleModels[0].boneTransforms[CURSOR_BONE]);
    BattleBoneSetParentMatrix(&g_BattleModels[1].rootMatrix, &g_BattleModels[1].boneTransforms[CURSOR_BONE]);
    BattleBoneSetParentMatrix(&g_BattleModels[2].rootMatrix, &g_BattleModels[2].boneTransforms[CURSOR_BONE]);
    for (i = 0; i < NUM_PARTY; i++) {
        g_BattleIdleAnimIds[i] = g_BattleData.actors[i].idleAnimId;
    }
    for (i = 0; i < NUM_PARTY; i++) {
        g_BattleModels[i].rootTrans.vx = g_BattleHomePositions[i].vx;
        g_BattleModels[i].rootTrans.vy = g_BattleHomePositions[i].vy;
        g_BattleModels[i].rootTrans.vz = g_BattleHomePositions[i].vz;
    }
}

void BattleParseEnemyModels(void) {
    s32 i;
    s32 j;
    s32 k;
    s32 file;
    BattleEnemyModelSettings* settings;
    BattleModel* model;

    for (i = ENEMY_MODEL_FILE; i < ENEMY_MODEL_FILE + NUM_ENEMY_TYPES; i++) {
        g_BattleModelFiles[i].header.settings.enemy =
            (BattleEnemyModelSettings*)((s32)g_BattleModelFiles[i].header.settings.enemy + (s32)&g_BattleModelFiles[i]);
    }
    for (k = ENEMY_MODEL_FILE; k < ENEMY_MODEL_FILE + NUM_ENEMY_TYPES; k++) {
        settings = g_BattleModelFiles[k].header.settings.enemy;
        for (j = 0; j < NUM_ENEMY_ANIM_SCRIPTS; j++) {
            settings->animScripts[j] += (s32)g_BattleModelFiles[k].header.settings.enemy;
        }
    }
    for (i = START_ENEMY; i < g_BattleEnemyModelFiles.enemyCount + START_ENEMY; i++) {
        file = g_BattleEnemyModelFiles.enemies[i - START_ENEMY].modelIndex;
        BattleUnitInitBonesAndMatrixes(i, MODEL_FILE_PART(file, g_BattleModelFiles[file].header.skeletonOffset));
        settings = g_BattleModelFiles[file].header.settings.enemy;
        g_BattleModels[i].deathType = settings->deathType;
        g_BattleModels[i].collisionRadius = settings->collisionRadius;
        g_BattleModels[i].shadowScaleX = settings->settings[0];
        g_BattleModels[i].shadowScaleZ = settings->settings[1];
        g_BattleModels[i].shadowOffsetZ = settings->settings[2];
        g_BattleModels[i].modelId = settings->modelId;
        if (g_BattleModels[i].deathType & DEATH_TYPE_HAS_WEAPON) {
            BattleBoneSetParentMatrix(&g_BattleModels[i].rootMatrix, g_BattleWeaponModels[i].bones);
            BattleGetWeaponBoneNumAndInitBones(
                &g_BattleWeaponModels[i].numBones,
                MODEL_FILE_PART(file,
                                g_BattleModelFiles[file].table.offsets[g_BattleModelFiles[file].table.numOffsets - 2]),
                i);
        }
        g_BattleHomePositions[i].vx = g_BattleEnemyModelFiles.enemies[i - START_ENEMY].position.vx;
        g_BattleHomePositions[i].vy = g_BattleEnemyModelFiles.enemies[i - START_ENEMY].position.vy;
        g_BattleHomePositions[i].vz = g_BattleEnemyModelFiles.enemies[i - START_ENEMY].position.vz;
        model = &g_BattleModels[i];
        g_BattleModels[i].rootRot.vx = model->rootRot.vz = 0;
        model->rootRot.vy = 0x800;
        g_BattleModels[i].defaultRotY = 0x800;
        for (file = 0; file < LEN(settings->boneIndices); file++) {
            g_BattleModels[i].boneIndices[file] = settings->boneIndices[file];
        }
    }
}

static void BattleEnemyModelsUpdateBonesPosClut(void) {
    s32 i;
    s32 actor;
    s32 id;

    for (i = 0; i < g_BattleEnemyModelFiles.count; i++) {
        for (id = START_ENEMY; id < NUM_BATTLE_UNIT; id++) {
            if (g_BattleModels[id].modelId == g_BattleEnemyModelFiles.modelIds[i]) {
                BattleModelSetTexturePages(id, i + 18);
                break;
            }
        }
        // the code needs the cast, the parameter is an s32
        BattleSetLoadTextureToVram(MODEL_FILE_TEXTURE(i + ENEMY_MODEL_FILE), (s16)(i + 18));
    }
    for (i = START_ENEMY; i < g_BattleEnemyModelFiles.enemyCount + START_ENEMY; i++) {
        id = g_BattleEnemyModelFiles.enemies[i - START_ENEMY].modelIndex;
        BattleStoreUnitClut(MODEL_FILE_TEXTURE(id), i);
    }
    g_BattleModels[3].clutOffset = 9 * CLUT_ROW;
    g_BattleModels[4].clutOffset = 12 * CLUT_ROW;
    g_BattleModels[5].clutOffset = 15 * CLUT_ROW;
    g_BattleModels[6].clutOffset = 18 * CLUT_ROW;
    g_BattleModels[7].clutOffset = 21 * CLUT_ROW;
    g_BattleModels[8].clutOffset = 24 * CLUT_ROW;
    for (i = START_ENEMY; i < NUM_BATTLE_UNIT; i++) {
        g_BattleModels[i].rootTrans.vx = g_BattleHomePositions[i].vx;
        g_BattleModels[i].rootTrans.vy = g_BattleHomePositions[i].vy;
        g_BattleModels[i].rootTrans.vz = g_BattleHomePositions[i].vz;
    }
}

// The actor is in the low half of the argument.
#define FADE_ACTOR ((actor << 16) >> 16)

// The unit scripts ask for the fades with a flag.
static void BattleModelStartFades(s32 actor) {
    s32 i;

    do { // keeps cc1 2.6.3 prologue saves before the actor index shift
        if (g_BattleModels[FADE_ACTOR].animControlFlags & ANIM_CTRL_FADE_OUT) {
            g_BattleModels[FADE_ACTOR].animControlFlags &= ~ANIM_CTRL_FADE_OUT;
            SCRATCH_S32(0) = BattleMovementRegister(BattleModelFadeOutTick);
            g_BattleMovementSlots[SCRATCH_S32(0)].modelFade.framesLeft = 14;
            g_BattleMovementSlots[SCRATCH_S32(0)].modelFade.actor = actor;
            g_BattleModels[FADE_ACTOR].blendAlpha = 0;
            g_BattleModels[FADE_ACTOR].colorR = g_BattleModels[FADE_ACTOR].colorG = g_BattleModels[FADE_ACTOR].colorB =
                0;
            for (i = 0; i < g_BattleModels[FADE_ACTOR].numBones; i++) {
                g_BattleModels[FADE_ACTOR].boneFlags[i] |= MODEL_SEMI_TRANS;
            }
            for (i = 0; i < g_BattleWeaponModels[FADE_ACTOR].numBones; i++) {
                g_BattleWeaponModels[FADE_ACTOR].boneFlags[i] |= MODEL_SEMI_TRANS;
            }
        }
        if (g_BattleModels[FADE_ACTOR].animControlFlags & ANIM_CTRL_FADE_IN) {
            g_BattleModels[FADE_ACTOR].animControlFlags &= ~ANIM_CTRL_FADE_IN;
            SCRATCH_S32(0) = BattleMovementRegister(BattleModelFadeInTick);
            g_BattleMovementSlots[SCRATCH_S32(0)].modelFade.framesLeft = 14;
            g_BattleMovementSlots[SCRATCH_S32(0)].modelFade.actor = actor;
            g_BattleModels[FADE_ACTOR].blendAlpha = FP12_ONE;
            g_BattleModels[FADE_ACTOR].colorR = g_BattleModels[FADE_ACTOR].colorG = g_BattleModels[FADE_ACTOR].colorB =
                0;
            g_BattleModels[FADE_ACTOR].specialFlags &= ~BATTLE_MODEL_INACTIVE;
            for (i = 0; i < g_BattleModels[FADE_ACTOR].numBones; i++) {
                g_BattleModels[FADE_ACTOR].boneFlags[i] |= MODEL_SEMI_TRANS;
            }
            for (i = 0; i < g_BattleWeaponModels[FADE_ACTOR].numBones; i++) {
                g_BattleWeaponModels[FADE_ACTOR].boneFlags[i] |= MODEL_SEMI_TRANS;
            }
        }
    } while (0);
}

// Makes a party member glow when their limit break has just become ready.
static void BattleStartLimitGlow(s16 actor) {
    s32 slot;

    if (((g_BattleMenuLimitReadyMask >> actor) & 1) && !((g_BattleLimitReadyMaskCopy >> actor) & 1)) {
        slot = BattleDetachedRegister(BattleLimitGlowTick);
        SCRATCH_S32(0) = slot;
        g_BattleDetachedSlots[slot].limitGlow.actor = actor;
        g_BattleModels[actor].colorR = 255;
        g_BattleModels[actor].blendAlpha = 0;
        g_BattleModels[actor].colorB = 0;
        g_BattleModels[actor].colorG = 0;
        g_BattleModels[actor].pulsePhase = 32;
    }
}

static void BattleModelFadeOutTick(void) {
    s16 actor;

    if (!g_BattlePaused) {
        actor = g_BattleMovementSlots[g_BattleMovementCursor].modelFade.actor;
        SCRATCH_S32(2) = actor;
        if (g_BattleMovementSlots[g_BattleMovementCursor].modelFade.framesLeft == 0) {
            g_BattleModels[actor].blendAlpha = 0;
            g_BattleModels[actor].specialFlags |= BATTLE_MODEL_INACTIVE;
            g_BattleMovementSlots[g_BattleMovementCursor].modelFade.id = -1;
            return;
        }
        g_BattleModels[actor].blendAlpha += 0x100;
        g_BattleMovementSlots[g_BattleMovementCursor].modelFade.framesLeft--;
    }
}

static void BattleModelFadeInTick(void) {
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    SCRATCH_S32(2) = g_BattleMovementSlots[g_BattleMovementCursor].modelFade.actor;
    if (g_BattleMovementSlots[g_BattleMovementCursor].modelFade.framesLeft == 0) {
        g_BattleModels[SCRATCH_S32(2)].blendAlpha = 0;
        for (i = 0; i < g_BattleModels[SCRATCH_S32(2)].numBones; i++) {
            g_BattleModels[SCRATCH_S32(2)].boneFlags[i] &= ~MODEL_SEMI_TRANS;
        }
        for (i = 0; i < g_BattleWeaponModels[SCRATCH_S32(2)].numBones; i++) {
            g_BattleWeaponModels[SCRATCH_S32(2)].boneFlags[i] &= ~MODEL_SEMI_TRANS;
        }
        g_BattleMovementSlots[g_BattleMovementCursor].modelFade.id = -1;
        return;
    }
    g_BattleModels[SCRATCH_S32(2)].blendAlpha -= 0x100;
    g_BattleMovementSlots[g_BattleMovementCursor].modelFade.framesLeft--;
}

static void BattleInitModelsAnimAndColor(void) {
    s32 i;

    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
        g_BattleModels[i].blendAlpha = 0;
        g_BattleModels[i].pulsePhase = 31;
        g_BattleModels[i].colorR = 0;
        g_BattleModels[i].colorG = 255;
        g_BattleModels[i].colorB = 0;
        g_BattleModels[i].specialFlags = BATTLE_MODEL_LOADED;
        g_BattleModels[i].animControlFlags = 0;
        g_BattleModels[i].animControlFlags |= ANIM_CTRL_RESTART;
        g_BattleModels[i].animId = 0;
        g_BattleModels[i].scale = FP12_ONE;
        g_BattleModels[i].ready = 1;
    }
    g_BattlePresentMaskCopy = g_BattleData.unitPresentMask;
}

#define QUEUE1_ENTRY g_BattleActionQueue[g_BattleQueue1Index]

#define QUEUE1_TARGET g_BattleQueueTargets[QUEUE1_ENTRY.targetIndex]

#define QUEUE1_IMPACT g_BattleImpacts[QUEUE1_TARGET.impactIndex]

// Plays the queued actions one after another, drawing the battle until the
// queue is empty and every unit has finished its script.
void BattleQueue1Execute(void) {
    s32 slot;

    g_BattleActionTargetCount = 0;
    if (QUEUE1_ENTRY.type == QUEUE_ENTRY_FADE_OUT) {
        BattleEffectRegister(BattleFadeToBlackTick);
        QUEUE1_ENTRY.type = QUEUE_ENTRY_ACTION;
    }
    if (QUEUE1_ENTRY.type == QUEUE_ENTRY_MESSAGE) {
        slot = BattleDetachedRegister(BattleShowMessageTick);
        g_BattleDetachedSlots[slot].message.stringId = QUEUE1_ENTRY.actorSlot;
        g_BattleDetachedSlots[slot].message.framesLeft = 30;
        QUEUE1_ENTRY.actorSlot = -1;
    }
    while (QUEUE1_ENTRY.actorSlot != -1) {
        if (g_BattleActorsReady) {
            g_BattleActorsReady = 0;
            BattleQueue1CameraInit();
            g_BattleActingSlot = QUEUE1_ENTRY.actorSlot;
            g_BattleModels[g_BattleActingSlot].animControlFlags |= ANIM_CTRL_RESTART;
            g_BattleModels[g_BattleActingSlot].ready = 0;
            g_BattleModels[g_BattleActingSlot].animId = QUEUE1_ENTRY.animId;
            g_BattleModels[g_BattleActingSlot].attackEffectId = QUEUE1_ENTRY.attackEffectId;
            g_BattleModels[g_BattleActingSlot].currentActionId = QUEUE1_ENTRY.cmdIndex;
            while (QUEUE1_TARGET.targetSlot != -1) {
                if (g_BattleQueueTargets[1].targetSlot == -1) {
                    g_BattleMultiTarget = 0;
                    g_BattleCameraFocusSlot = QUEUE1_TARGET.targetSlot;
                    g_BattleModels[g_BattleCameraFocusSlot].hurtAnimId = QUEUE1_TARGET.hurtAnimId;
                    if (g_BattleCameraFocusSlot < START_ENEMY) {
                        if (g_BattleModels[g_BattleCameraFocusSlot].hurtAnimId !=
                            g_BattleIdleAnimIds[g_BattleCameraFocusSlot]) {
                            g_BattleModels[g_BattleCameraFocusSlot].ready = 0;
                        }
                    } else if (g_BattleModels[g_BattleCameraFocusSlot].hurtAnimId != 0) {
                        g_BattleModels[g_BattleCameraFocusSlot].ready = 0;
                    }
                    g_BattleTargetEffects[g_BattleCameraFocusSlot].impactIndex = QUEUE1_TARGET.impactIndex;
                    g_BattleTargetEffects[g_BattleCameraFocusSlot].damage = QUEUE1_IMPACT.damage;
                    g_BattleTargetEffects[g_BattleCameraFocusSlot].damageFlags = QUEUE1_IMPACT.damageFlags;
                    g_BattleTargetEffects[g_BattleCameraFocusSlot].impactSfxId = QUEUE1_IMPACT.impactSfxId;
                    g_BattleTargetEffects[g_BattleCameraFocusSlot].impactEffectId = QUEUE1_IMPACT.impactEffectId;
                } else {
                    g_BattleMultiTarget = 1;
                    g_BattleTargetSlots[QUEUE1_ENTRY.targetIndex] = QUEUE1_TARGET.targetSlot;
                    g_BattleModels[g_BattleTargetSlots[QUEUE1_ENTRY.targetIndex]].hurtAnimId =
                        QUEUE1_TARGET.hurtAnimId;
                    if (g_BattleTargetSlots[QUEUE1_ENTRY.targetIndex] < START_ENEMY) {
                        if (g_BattleModels[g_BattleTargetSlots[QUEUE1_ENTRY.targetIndex]].hurtAnimId !=
                            g_BattleIdleAnimIds[g_BattleTargetSlots[QUEUE1_ENTRY.targetIndex]]) {
                            g_BattleModels[g_BattleTargetSlots[QUEUE1_ENTRY.targetIndex]].ready = 0;
                        }
                    } else if (g_BattleModels[g_BattleTargetSlots[QUEUE1_ENTRY.targetIndex]].hurtAnimId != 0) {
                        g_BattleModels[g_BattleTargetSlots[QUEUE1_ENTRY.targetIndex]].ready = 0;
                    }
                    g_BattleTargetEffects[QUEUE1_TARGET.targetSlot].impactIndex = QUEUE1_TARGET.impactIndex;
                    g_BattleTargetEffects[QUEUE1_TARGET.targetSlot].damage = QUEUE1_IMPACT.damage;
                    g_BattleTargetEffects[QUEUE1_TARGET.targetSlot].damageFlags = QUEUE1_IMPACT.damageFlags;
                    g_BattleTargetEffects[QUEUE1_TARGET.targetSlot].impactSfxId = QUEUE1_IMPACT.impactSfxId;
                    g_BattleTargetEffects[QUEUE1_TARGET.targetSlot].impactEffectId = QUEUE1_IMPACT.impactEffectId;
                    g_BattleActionTargetCount++;
                }
                QUEUE1_ENTRY.targetIndex++;
            }
        }
        BattleQueue1UpdateTargMasks();
        BattleUpdateRender();
        if (g_BattleActorsReady) {
            g_BattleQueue1Index++;
        }
    }
    g_BattleQueue1Index = 0;
    BattleUpdateRender();
}

static void BattleQueue1UpdateTargMasks(void) {
    s32 i;

    g_BattleCurrentTargetMask = 0;
    if (g_BattleMultiTarget) {
        for (i = 0; i < g_BattleActionTargetCount; i++) {
            g_BattleCurrentTargetMask = (1 << g_BattleTargetSlots[i]) | g_BattleCurrentTargetMask;
        }
    } else {
        g_BattleCurrentTargetMask = 1 << g_BattleCameraFocusSlot;
    }
}

static void BattleWaitPauseEnd(void) {
    while (g_SavemapBusy) {
        g_BattleCdromBusy = SystemCdromReadChain();
    }
}

// Draws one frame. The units are ready for the next action once all of them
// have finished their scripts and no effect is left.
void BattleUpdateRender(void) {
    s32 i;

    g_BattleStagePolyCount = 0;
    g_BattleStageDrawnPolyCount = 0;
    g_BattleCdromBusy = SystemCdromReadChain();
    ClearOTagR((u_long*)g_cDb->otStage, 1);
    ClearOTagR((u_long*)&g_cDb->otStage[1], 1);
    ClearOTagR((u_long*)g_cDb->ot, LEN(g_cDb->ot));
    ClearOTagR((u_long*)g_cDb->otFront, LEN(g_cDb->otFront));
    ClearOTagR((u_long*)g_cDb->otBanner, LEN(g_cDb->otBanner));
    ClearOTagR((u_long*)g_cDb->otScreen, LEN(g_cDb->otScreen));
    g_BattlePrim = g_dbIndex == 0 ? (DR_MODE*)BATTLE_PRIMS_0 : (DR_MODE*)BATTLE_PRIMS_1;
    BattleAddSemiTransMode(1);
    BattleUpdateScene();
    for (i = 0; i < NUM_BATTLE_UNIT; i++) {
        if (!g_BattleModels[i].ready) {
            g_BattleActorsReady = 0;
            break;
        }
        if (g_BattleEffectCount == 0) {
            g_BattleActorsReady = 1;
        } else {
            g_BattleActorsReady = 0;
        }
    }
    BattleUpdateUnits();
    BattleUpdateIdleAnims();
    BattleAddSemiTransMode(2);
    BattleBannerUpdate((OT_TYPE*)g_cDb->otBanner);
    if (!g_BattleGraphReset) {
        ResetGraph(1);
        g_BattleGraphReset = 1;
    }
    g_BattleRenderCounter++;
    BattleCheckPrimOverflow();
    BattleWaitPauseEnd();
    g_BattleFrameScanlines = VSync(1);
    BattleFlipDoubleBuffer();
    g_BattleLimitReadyMaskCopy = g_BattleMenuLimitReadyMask;
}

// Moves the party on to the idle animation of their current state.
static void BattleUpdateIdleAnims(void) {
    s32 i;

    if (g_BattleVictoryHandled != BATTLE_END_HANDLED && g_BattleVictoryPending) {
        for (i = 0; i < NUM_PARTY; i++) {
            g_BattleIdleAnimIds[i] = g_BattleData.actors[i].idleAnimId;
            g_BattleModels[i].animControlFlags |= ANIM_CTRL_RESTART;
            g_BattleModels[i].animId = g_BattleIdleAnimIds[i];
        }
    } else {
        for (i = 0; i < NUM_PARTY; i++) {
            g_BattleIdleAnimIds[i] = g_BattleData.actors[i].idleAnimId;
            if (g_BattleModels[i].animId != g_BattleIdleAnimIds[i] && g_BattleModels[i].ready == 1) {
                g_BattleModels[i].animControlFlags |= ANIM_CTRL_RESTART;
                g_BattleModels[i].animId = g_BattleIdleAnimIds[i];
            }
        }
    }
}

static void BattleAddSemiTransMode(s32 abr) {
    DR_MODE* drMode;

    SetDrawMode(g_BattlePrim, 1, 1, (abr & 3) << 5, NULL);
    drMode = g_BattlePrim;
    g_BattlePrim = drMode + 1;
    AddPrim(&g_cDb->otStage[1], drMode);
}

static void BattleUpdateScene(void) {
    BattleDrawStage();
    switch (g_BattlePhase) {
    case BATTLE_PHASE_WAIT_PLAYERS:
        BattleUpdateEnemyAnims();
        BattleMovementUpdate();
        BattleDrawEnemies();
        break;
    case BATTLE_PHASE_LOAD_ENEMIES:
    case BATTLE_PHASE_WAIT_ENEMIES:
    case BATTLE_PHASE_INIT_ENEMIES:
        break;
    case BATTLE_PHASE_INTRO:
    case BATTLE_PHASE_RUNNING:
    case BATTLE_PHASE_ENDED:
    default:
        BattleUpdatePartyAnims();
        BattleUpdateEnemyAnims();
        BattleMovementUpdate();
        BattleDrawParty();
        BattleDrawEnemies();
        BattleProcessEffectEvents();
        break;
    }
    g_BattleCdromBusy = SystemCdromReadChain();
    BattleUpdateScreenPositions();
    g_BattlePresentMaskCopy = g_BattleData.unitPresentMask;
    BattleCheckEnd();
    BattleRunCameraScripts(g_BattleActionQueue[0].cameraId, g_BattleModels[g_BattleActingSlot].attackEffectId);
    BattleCameraUpdate();
    BattleDetachedUpdate();
    BattleEffectUpdate();
    BattleUpdateCameraMatrix(&g_BattleWorldView, &g_BattleCameraMatrix, &g_BattleCameraPos, &g_BattleCameraTarget);
    BattleUpdateModelCluts();
}

static void BattleCheckEnd(void) {
    if (g_BattleVictoryHandled != BATTLE_END_HANDLED && g_BattleVictoryPending) {
        g_BattlePhase = BATTLE_PHASE_ENDED;
        BattleEndPause();
        g_BattleVictoryHandled = BATTLE_END_HANDLED;
        BattleQueue1CameraInit();
    }
    if (g_BattleVictoryPending) {
        g_BattleActionQueue[0].cameraId = CAM_SCRIPT_VICTORY;
    }
    if (g_BattleVictoryHandled != BATTLE_END_HANDLED && (g_BattleEndMode & 1)) {
        g_BattlePhase = BATTLE_PHASE_ENDED;
        BattleEndPause();
        g_BattleVictoryHandled = BATTLE_END_HANDLED;
        BattleQueue1CameraInit();
    }
    if (g_BattleEndMode & 1) {
        g_BattleActionQueue[0].cameraId = CAM_SCRIPT_IDLE;
    }
}

// Handles what the magic overlays have reported since the last frame.
static void BattleProcessEffectEvents(void) {
    s16* event;
    s32 target;
    s32 slot;
    s32 type;

    for (;;) {
        type = BattleEventQueuePop(&event);
        if (type == 0) {
            return;
        }
        switch (type) {
        case 3:
            break;
        case BATTLE_EVENT_TARGET_IMPACT:
            target = event[0];
            slot = BattleEffectRegister(BattleImpactTick);
            g_BattleEffectSlots[slot].impact.framesLeft = 1;
            g_BattleEffectSlots[slot].impact.target = target;
            g_BattleEffectSlots[slot].impact.damage = g_BattleTargetEffects[target].damage;
            g_BattleEffectSlots[slot].impact.damageFlags = g_BattleTargetEffects[target].damageFlags;
            g_BattleEffectSlots[slot].impact.attacker = g_BattleActingSlot;
            g_BattleEffectSlots[slot].impact.sfxId = g_BattleTargetEffects[target].impactSfxId;
            g_BattleEffectSlots[slot].impact.effectId = g_BattleTargetEffects[target].impactEffectId;
            g_BattleEffectSlots[slot].impact.impactIndex = g_BattleTargetEffects[target].impactIndex;
            break;
        case BATTLE_EVENT_EFFECT_MODEL_START:
            g_BattleEffectModelStartPos.vx = event[2];
            g_BattleEffectModelStartPos.vy = event[3];
            g_BattleEffectModelStartPos.vz = event[4];
            BattleEffectRegister(BattleEffectModelTick);
            g_BattleEffectModelState = EFFECT_MODEL_STARTING;
            break;
        case BATTLE_EVENT_EFFECT_MODEL_END:
            g_BattleEffectModelState = EFFECT_MODEL_ENDING;
            break;
        }
    }
}

static void BattleUpdatePartyAnims(void) {
    s32 actor;

    for (actor = 0; actor < NUM_PARTY; actor++) {
        BattleModelStartFades((s16)actor);
        if (!(g_BattleModels[actor].specialFlags & BATTLE_MODEL_INACTIVE)) {
            BattleExecuteUnitAnimScript(actor, g_BattleModelFiles[actor].header.settings.player->animScripts,
                                        g_BattleModelFiles[actor].header.animations, g_BattleModelFiles[actor].bytes);
        }
    }
}

static void BattleUpdateEnemyAnims(void) {
    s32 i;
    s32 file;

    for (i = START_ENEMY; i < g_BattleEnemyModelFiles.enemyCount + START_ENEMY; i++) {
        BattleModelStartFades((s16)i);
        if (g_BattleModels[i].specialFlags & BATTLE_MODEL_LOADED) {
            file = g_BattleEnemyModelFiles.enemies[i - START_ENEMY].modelIndex;
            BattleExecuteUnitAnimScript(i, g_BattleModelFiles[file].header.settings.enemy->animScripts,
                                        g_BattleModelFiles[file].header.animations, g_BattleModelFiles[file].bytes);
        }
    }
}

static void BattleUpdateScreenPositions(void) {
    long sxy;
    long p;
    long flag;
    s32 i;

    for (i = 0; i < NUM_BATTLE_UNIT; i++) {
        SetRotMatrix(&g_BattleModels[i].boneTransforms[0].m);
        SetTransMatrix(&g_BattleModels[i].boneTransforms[0].m);
        RotTransPers(&g_BattleOrigin, &sxy, &p, &flag);
        g_modelScreenPos[i].x = sxy;
        g_modelScreenPos[i].y = sxy >> 16;
    }
}

// The first parts are the background, behind everything else.
static void BattleDrawStage(void) {
    s32 i;

    SetFarColor(g_BattleStageTint.color.r, g_BattleStageTint.color.g, g_BattleStageTint.color.b);
    RotMatrixYXZ(&g_BattleStageBones[0].rot, &g_BattleStageBones[0].m);
    BattleUpdateMatrixWithSelfAndParentAndSetToGte(g_BattleStageBones);
    if (g_BattleStageType == STAGE_TYPE_MOVING) {
        g_BattlePrim = BattleModelAddPrims(STAGE_MODEL(1), g_cDb->otStage, 0, g_BattlePrim, MODEL_NO_DEPTH_CUE,
                                           g_BattleStageTint.level, 0, &g_BattleStagePolyCount, &g_BattleStageDrawnPolyCount);
        for (i = 2; i < g_BattleStage.header.numOffsets - 1; i++) {
            g_BattlePrim =
                BattleModelAddPrims(STAGE_MODEL(i), g_cDb->ot, 12, g_BattlePrim, MODEL_NO_DEPTH_CUE, g_BattleStageTint.level,
                                    0, &g_BattleStagePolyCount, &g_BattleStageDrawnPolyCount);
        }
    }
    if (g_BattleStageType == STAGE_TYPE_NORMAL) {
        for (i = 0; i < 17; i++) {
            g_BattlePrim =
                BattleModelAddPrims(STAGE_MODEL(i), g_cDb->otStage, 0, g_BattlePrim, MODEL_NO_DEPTH_CUE,
                                    g_BattleStageTint.level, 0, &g_BattleStagePolyCount, &g_BattleStageDrawnPolyCount);
        }
        for (i = 17; i < g_BattleStage.header.numOffsets - 1; i++) {
            g_BattlePrim =
                BattleModelAddPrims(STAGE_MODEL(i), g_cDb->ot, 12, g_BattlePrim, MODEL_NO_DEPTH_CUE, g_BattleStageTint.level,
                                    0, &g_BattleStagePolyCount, &g_BattleStageDrawnPolyCount);
        }
    }
    if (g_BattleStageType == STAGE_TYPE_ELEVATOR) {
        for (i = 0; i < 10; i++) {
            g_BattlePrim =
                BattleModelAddPrims(STAGE_MODEL(i), g_cDb->otStage, 0, g_BattlePrim, MODEL_NO_DEPTH_CUE,
                                    g_BattleStageTint.level, 0, &g_BattleStagePolyCount, &g_BattleStageDrawnPolyCount);
        }
        for (i = 10; i < g_BattleStage.header.numOffsets - 1; i++) {
            g_BattlePrim =
                BattleModelAddPrims(STAGE_MODEL(i), g_cDb->ot, 12, g_BattlePrim, MODEL_NO_DEPTH_CUE, g_BattleStageTint.level,
                                    0, &g_BattleStagePolyCount, &g_BattleStageDrawnPolyCount);
        }
    }
}

static void BattleDrawParty(void) {
    if (!(g_BattleModels[0].specialFlags & BATTLE_MODEL_INACTIVE)) {
        BattleDrawModel(0);
        BattleDrawWeapon(0);
    }
    if (!(g_BattleModels[1].specialFlags & BATTLE_MODEL_INACTIVE)) {
        BattleDrawModel(1);
        BattleDrawWeapon(1);
    }
    if (!(g_BattleModels[2].specialFlags & BATTLE_MODEL_INACTIVE)) {
        BattleDrawModel(2);
        BattleDrawWeapon(2);
    }
}

static void BattleDrawEnemies(void) {
    s32 i;

    for (i = START_ENEMY; i < g_BattleEnemyModelFiles.enemyCount + START_ENEMY; i++) {
        if (!(g_BattleModels[i].specialFlags & BATTLE_MODEL_LOADED)) {
            continue;
        }
        BattleDrawModel(i);
        if (g_BattleModels[i].deathType & DEATH_TYPE_HAS_WEAPON) {
            BattleDrawWeapon(i);
        }
    }
}

void BattleDrawModel(s16 actor) {
    s32 unused[2];
    s32 i;
    BattleModel* model;
    BattleModelSub* root;
    BattleModelSub* bone;

    BattleModelSub* saved = (BattleModelSub*)getScratchAddr(136);

    SCRATCH_S32(3) = 0;
    SCRATCH_S32(0) = SCRATCH_S32(1) = SCRATCH_S32(2) = g_BattleModels[actor].scale;
    RotMatrixYXZ(&MODEL_ROOT(g_BattleModels[actor])->rot, &MODEL_ROOT(g_BattleModels[actor])->m);
    BattleUpdateMatrixWithSelfAndParentAndSetToGte(MODEL_ROOT(g_BattleModels[actor]));
    ScaleMatrix(&MODEL_ROOT(g_BattleModels[actor])->m, SCRATCH_VECTOR);
    SetRotMatrix(&MODEL_ROOT(g_BattleModels[actor])->m);
    SetTransMatrix(&MODEL_ROOT(g_BattleModels[actor])->m);
    SetFarColor(g_BattleModels[actor].colorR, g_BattleModels[actor].colorG, g_BattleModels[actor].colorB);
    BattleDrawUnitMarkers(actor);
    for (i = 0; i < g_BattleModels[actor].numBones; i++) {
        RotMatrixYXZ(&g_BattleModels[actor].boneTransforms[i].rot, &g_BattleModels[actor].boneTransforms[i].m);
    }
    for (i = 0; i < g_BattleModels[actor].numBones; i++) {
        BattleUpdateMatrixWithSelfAndParentAndSetToGte(&g_BattleModels[actor].boneTransforms[i]);
        if (g_BattleModels[actor].boneModels[i] != NULL) {
            g_BattlePrim = BattleModelAddPrims(g_BattleModels[actor].boneModels[i], g_cDb->ot, 12, g_BattlePrim,
                                               g_BattleModels[actor].boneFlags[i], g_BattleModels[actor].blendAlpha,
                                               g_BattleModels[actor].clutOffset, &g_BattleStagePolyCount,
                                               &g_BattleStageDrawnPolyCount);
        }
    }
    // The shadow lies on the ground below the first bone.
    memcpy(&saved[0], &g_BattleModels[actor].boneTransforms[0], sizeof(BattleModelSub));
    memcpy(&saved[1], MODEL_ROOT(g_BattleModels[actor]), sizeof(BattleModelSub));
    model = &g_BattleModels[actor];
    root = MODEL_ROOT(g_BattleModels[actor]);

    g_BattleModels[actor].rootTrans.vy = 0;
    g_BattleModels[actor].boneTransforms[0].trans.vy = 0;
    g_BattleModels[actor].boneTransforms[0].rot.vx = 0;
    g_BattleModels[actor].boneTransforms[0].rot.vz = 0;
    g_BattleModels[actor].boneTransforms[0].trans.vz += g_BattleModels[actor].shadowOffsetZ;
    SCRATCH_S32(0) = SCRATCH_S32(1) = SCRATCH_S32(2) = g_BattleModels[actor].scale;
    SCRATCH_S32(3) = 0;
    RotMatrixYXZ(&root->rot, &root->m);
    BattleUpdateMatrixWithSelfAndParentAndSetToGte(root);
    ScaleMatrix(&root->m, SCRATCH_VECTOR);
    SetRotMatrix(&root->m);
    SetTransMatrix(&root->m);
    bone = &g_BattleModels[actor].boneTransforms[0];

    SCRATCH_S32(0) = g_BattleModels[actor].shadowScaleX;
    SCRATCH_S32(1) = FP12_ONE;
    SCRATCH_S32(2) = g_BattleModels[actor].shadowScaleZ;
    SCRATCH_S32(3) = 0;
    RotMatrixYXZ(&bone->rot, &bone->m);
    BattleUpdateMatrixWithSelfAndParentAndSetToGte(bone);
    ScaleMatrix(&bone->m, SCRATCH_VECTOR);
    SetRotMatrix(&bone->m);
    SetTransMatrix(&bone->m);
    g_BattlePrim =
        BattleModelAddPrims(g_BattleShadowModel, &g_cDb->otStage[1], 0, g_BattlePrim, 0,
                            g_BattleModels[actor].blendAlpha, 0, &g_BattleStagePolyCount, &g_BattleStageDrawnPolyCount);
    memcpy(bone, &saved[0], sizeof(BattleModelSub));
    memcpy(MODEL_ROOT(g_BattleModels[actor]), &saved[1], sizeof(BattleModelSub));
}

void BattleUpdateMatrixWithSelfAndParentAndSetToGte(BattleModelSub* modelSub) {
    MATRIX_SCRATCH->parent = modelSub->parentMatrix;
    MATRIX_SCRATCH->matrix = *MATRIX_SCRATCH->parent;
    MulMatrix2(&MATRIX_SCRATCH->matrix, &modelSub->m);
    gte_SetRotMatrix(&MATRIX_SCRATCH->matrix);
    gte_SetTransMatrix(&MATRIX_SCRATCH->matrix);
    gte_ldv0(&modelSub->trans);
    gte_rt();
    gte_stlvnl(modelSub->m.t);
    gte_SetRotMatrix(&modelSub->m);
    gte_SetTransMatrix(&modelSub->m);
}

static void BattleDrawWeapon(s16 actor) {
    s32 i;

    SetRotMatrix(&g_BattleModels[actor].rootMatrix);
    SetTransMatrix(&g_BattleModels[actor].rootMatrix);
    for (i = 0; i < g_BattleWeaponModels[actor].numBones; i++) {
        RotMatrixYXZ(&g_BattleWeaponModels[actor].bones[i].rot, &g_BattleWeaponModels[actor].bones[i].m);
    }
    for (i = 0; i < g_BattleWeaponModels[actor].numBones; i++) {
        BattleUpdateMatrixWithSelfAndParentAndSetToGte(&g_BattleWeaponModels[actor].bones[i]);
        if (g_BattleWeaponModels[actor].boneModels[i] == NULL) {
            continue;
        }
        g_BattlePrim = BattleModelAddPrims(g_BattleWeaponModels[actor].boneModels[i], g_cDb->ot, 12, g_BattlePrim,
                                           g_BattleWeaponModels[actor].boneFlags[i], g_BattleModels[actor].blendAlpha,
                                           g_BattleModels[actor].clutOffset, &g_BattleStagePolyCount,
                                           &g_BattleStageDrawnPolyCount);
    }
}

static void BattleModelSetTexturePages(s16 actor, s16 page) {
    s32 i;
    s32* model;

    for (i = 0; i < g_BattleModels[actor].numBones; i++) {
        model = g_BattleModels[actor].boneModels[i];
        if (model != NULL) {
            BattleModelAddTexturePage(model, page);
        }
    }
}

static void BattleLoadStageTexture(void) {
    BattleStageFile* file = (BattleStageFile*)BATTLE_LOAD_BUFFER;

    BattleSetLoadTimToVram((u_long*)(file->bytes + file->header.offsets[file->header.numOffsets - 1]), 0, 0, 0);
}

void BattleUnitInitBonesAndMatrixes(s16 actor, void* skeleton) {
    BattleBoneSetParentMatrix(&g_BattleStageBones[0].m, MODEL_ROOT(g_BattleModels[actor]));
    BattleBoneSetParentMatrix(&g_BattleModels[actor].rootMatrix, g_BattleModels[actor].boneTransforms);
    BattleGetModelBoneNumAndInitBones(&g_BattleModels[actor].numBones, skeleton, actor);
}

void BattleBoneSetParentMatrix(MATRIX* parent, BattleModelSub* bone) { bone->parentMatrix = parent; }

// Restarts the camera scripts. The frame counter picks one of three variants or, one time in four, keeps the last one.
void BattleQueue1CameraInit(void) {
    u8 variant;

    g_BattleCameraPosStates[0].cursor = g_BattleCameraPosStates[1].cursor = g_BattleCameraPosStates[2].cursor =
        g_BattleCameraTargetStates[0].cursor = g_BattleCameraTargetStates[1].cursor =
            g_BattleCameraTargetStates[2].cursor = 0xFF;
    BattleCameraResetCallbacks();
    if (g_BattleCameraVariant != 3) {
        variant = g_BattleRenderCounter & 3;
        if (variant != 3) {
            g_BattleCameraVariant = variant;
        }
    }
}

static void BattleUpdateCameraMatrix(BattleModelSub* view, MATRIX* camera, SVECTOR* cameraPos, SVECTOR* cameraTarget) {
    BattleLookAt(camera, cameraPos, cameraTarget, &g_BattleCameraUp);
    RotMatrixYXZ(&view->rot, &view->m);
    TransMatrix(&view->m, (VECTOR*)&view->trans);
    MulMatrix2(camera, &view->m);
    SetRotMatrix(camera);
    SetTransMatrix(camera);
    gte_ldv0(&view->trans);
    gte_rt();
    gte_stlvnl(view->m.t);
    ScaleMatrix(&view->m, &g_BattleWorldScale);
    SetRotMatrix(&view->m);
    SetTransMatrix(&view->m);
}

void BattlePlayMenuSound(u16 soundId) {
    g_AkaoCmd.opcode = AKAO_PLAY_MENU_SOUND;
    g_AkaoCmd.params[0] = soundId;
    g_AkaoCmd.params[1] = soundId;
    AkaoExec();
}

void BattlePlaySoundCentered(u16 soundId) {
    g_AkaoCmd.opcode = AKAO_PLAY_SOUND;
    g_AkaoCmd.params[0] = AKAO_PAN_CENTER;
    g_AkaoCmd.params[1] = soundId;
    AkaoExec();
}

static void BattleInitStageBackground(u8 off) { BattleBackdropInit(off == 0, 134, 0x7E14); }

static void BattleDrawStageBackground(u8 off) { BattleBackdropDraw(off == 0); }

static void BattleOverrideFirstAction(void) {
    if (g_BattleActionQueue[0].actorSlot == 2) {
        g_BattleActionQueue[0].animId = ANIM_LIMITS;
        g_BattleActionQueue[0].cmdIndex = CMD_LIMIT;
        g_BattleActionQueue[0].attackEffectId = 0;
        g_BattleActionQueue[0].cameraId = 50;
    }
}

static void BattleCheckPrimOverflow(void) {
    if (g_dbIndex == 0) {
        g_BattlePrimEnd0 = g_BattlePrim;
        if ((u32)g_BattlePrim > BATTLE_PRIMS_1) {
            PadStop();
            ResetGraph(1);
            StopCallback();
            SystemError('b', 0);
        }
    } else {
        g_BattlePrimEnd1 = g_BattlePrim;
        if ((u32)g_BattlePrim > BATTLE_PRIMS_END) {
            PadStop();
            ResetGraph(1);
            StopCallback();
            SystemError('b', 1);
        }
    }
}
