//! PSYQ=3.3 CC1=2.6.3 COMM=true
// Start of a battle in the retail release.
#include "battle/battle_private.h"

#ifdef RETAIL_JP
#define LBA_SEFFECT 28048
#else
#define LBA_SEFFECT 30046
#endif

extern u8 g_BattleEnemyMarkerHidden;
extern u8 g_BattleEnemyMarkerHiddenOnce;

extern CVECTOR g_BattleStageFarColor;

void BattleLoadFirstEnemy(void);
void BattleLoadSecondEnemy(void);
void BattleLoadThirdPlayer(void);
void BattleLoadPlayerFinish(void);
void BattleEnemyInitBonesAndAnims(void);
void BattleSetupEnemyModelFiles(void);
void BattlePlayerModelsUpdateBonesPos(void);
void BattleParseEnemyModels(void);
void BattleEnemyModelsUpdateBonesPosClut(void);
s32 BattleLoadEnemyModel(s32 slot);
void BattleLoadEnemyTexture(s32 slot);
void BattleInitModelsAnimAndColor(s32 first, s32 end);
void BattleUpdateRender(void);
void BattleLoadStageTexture(void);

// Start of a battle that directly follows another: the last enemies finish
// dying, then the next ones are loaded in their place.
void BattleNextStartSeq(void) {
    volatile s32 waiting;
    s32 i;

#ifndef RETAIL_JP
    g_BattlePhase = BATTLE_PHASE_ENDED;
#endif
    for (i = START_ENEMY; i < NUM_BATTLE_ACTOR; i++) {
        g_BattleModels[i].specialFlags = (g_BattleModels[i].specialFlags | BATTLE_MODEL_REMOVED) & ~BATTLE_MODEL_LOADED;
    }
    BattlePlaySavemapDoneSound();
    BattleSetupEnemyModelFiles();
    g_BattleOpeningCamera = NEXT_BATTLE_OPENING_CAMERA;
    g_BattleActionQueue[g_BattleQueue1Index].cameraId = CAM_SCRIPT_OPENING;
    BattleQueue1CameraInit();
    waiting = 1;
    g_BattleVictoryHandled = 0;
    g_BattleEndMode8Handled = 0;
    g_BattleEndMode1Handled = 0;
    while (waiting) {
        waiting = 1;
        if (!(g_BattleActorStates[4].flags & ACTOR_DYING) && !(g_BattleActorStates[5].flags & ACTOR_DYING) &&
            !(g_BattleActorStates[6].flags & ACTOR_DYING) && !(g_BattleActorStates[7].flags & ACTOR_DYING) &&
            !(g_BattleActorStates[8].flags & ACTOR_DYING) && !(g_BattleActorStates[9].flags & ACTOR_DYING)) {
            waiting = 0;
        }
        BattleUpdateRender();
    }
    for (i = START_ENEMY; i < NUM_BATTLE_ACTOR; i++) {
        BattleModelResetPose(i);
    }
    g_BattlePhase = BATTLE_PHASE_NEXT_LOAD_ENEMIES;
    while (1) {
        switch (g_BattlePhase) {
        case BATTLE_PHASE_NEXT_LOAD_ENEMIES:
            g_BattleStartTimer = 30;
            BattleLoadFirstEnemy();
            BattleUpdateRender();
            g_BattlePhase = BATTLE_PHASE_NEXT_WAIT_ENEMIES;
            break;
        case BATTLE_PHASE_NEXT_WAIT_ENEMIES:
            BattleUpdateRender();
            if (g_BattleEnemyModelFiles.count == g_BattleLoadStep && g_BattleCdromBusy == 0) {
                BattleParseEnemyModels();
                g_BattlePhase = BATTLE_PHASE_NEXT_INIT_ENEMIES;
            }
            break;
        case BATTLE_PHASE_NEXT_INIT_ENEMIES:
            BattleUpdateRender();
            BattleEnemyInitBonesAndAnims();
            for (i = START_ENEMY; i < g_BattleEnemyModelFiles.enemyCount + START_ENEMY; i++) {
                g_BattleModels[i].animControlFlags |= ANIM_CTRL_FADE_IN;
            }
            g_BattlePhase = BATTLE_PHASE_NEXT_INTRO;
            break;
        case BATTLE_PHASE_NEXT_INTRO:
            BattleUpdateRender();
            if (g_BattleStartTimer == 0) {
                g_BattlePhase = BATTLE_PHASE_RUNNING;
            }
            break;
        default:
            return;
        }
    }
}

void BattleEnemyPlayInitAnims(void) {
    s32 actor;
    s32 steps;
    s32 i;
    BattleModelFile* file;

    if (g_BattleData.activeEncounter.setup.flags & SETUP_NO_INTRO_ANIMS) {
        return;
    }
    steps = 4;
    for (actor = START_ENEMY + 1; actor < g_BattleEnemyModelFiles.enemyCount + START_ENEMY; actor++) {
        for (i = 0; i < steps; i++) {
            file = g_BattleModelFiles[g_BattleEnemyModelFiles.enemies[actor - START_ENEMY].modelIndex];
            BattleExecuteUnitAnimScript(actor, file->settings->animScripts, file->animations, file);
        }
        steps += 4;
    }
}

void BattleResetDisplay(void) {
    BattleInitDisplay(320, 240, g_BattleProjection, g_BattleBackgroundR, g_BattleBackgroundG, g_BattleBackgroundB);
}

void BattleStartMenu(void) {
    g_BattleLoadVsyncMode = 4;
    BattleSetVsyncMode(4);
    BattleMenuInit();
    BattleMenuWidgetOpen(-1, -1, 0);
    g_VSyncRenderMode = 2;
}

void BattleLoadStage(void) {
    BattleSetupEnemyModelFiles();
    SysCdromLoadLzs(g_BattleCameraFiles[g_BattleSetupType * 2 + FILE_SECTOR],
                    g_BattleCameraFiles[g_BattleSetupType * 2 + FILE_SIZE], BATTLE_CAMERA_BUFFER, NULL);
    SysCdromLoadLzs(g_BattleStageFiles[g_BattleData.activeEncounter.setup.stageID * 2 + FILE_SECTOR],
                    g_BattleStageFiles[g_BattleData.activeEncounter.setup.stageID * 2 + FILE_SIZE], BATTLE_LOAD_BUFFER,
                    NULL);
    BattleLoadStageTexture();
    SysMemCopy(&g_BattleStage, BATTLE_LOAD_BUFFER, 0x8D04);
    DrawSync(0);
}

// The enemy model files are read one after another into a work buffer. Each
// read's callback unpacks the file and starts the next read.
void BattleLoadFirstEnemy(void) {
    SysCdromStartLoadLzs(g_BattleEnemyFiles[g_BattleEnemyModelFiles.modelIds[0] * 2 + FILE_SECTOR],
                         g_BattleEnemyFiles[g_BattleEnemyModelFiles.modelIds[0] * 2 + FILE_SIZE], BATTLE_LOAD_BUFFER,
                         &BattleLoadSecondEnemy);
    BattleCdromReadChain();
}

void BattleLoadEnemyFinish(void) {
    BattleLoadEnemyTexture(2);
    BattleLoadEnemyModel(2);
    g_BattleLoadStep = 3;
}

void BattleLoadThirdEnemy(void) {
    s32 size;

    BattleLoadEnemyTexture(1);
    size = BattleLoadEnemyModel(1);
    g_BattleLoadStep = 2;
    g_BattleModelFiles[ENEMY_MODEL_FILE + 2] = (BattleModelFile*)(size + (u8*)g_BattleModelFiles[ENEMY_MODEL_FILE + 1]);
    if (g_BattleEnemyModelFiles.count >= 3) {
        SysCdromStartLoadLzs(g_BattleEnemyFiles[g_BattleEnemyModelFiles.modelIds[2] * 2 + FILE_SECTOR],
                             g_BattleEnemyFiles[g_BattleEnemyModelFiles.modelIds[2] * 2 + FILE_SIZE],
                             BATTLE_LOAD_BUFFER, BattleLoadEnemyFinish);
        BattleCdromReadChain();
    }
}

void BattleLoadSecondEnemy(void) {
    s32 size;

    g_BattleModelFiles[ENEMY_MODEL_FILE] = (BattleModelFile*)g_BattleEnemyModelData;
    BattleLoadEnemyTexture(0);
    size = BattleLoadEnemyModel(0);
    g_BattleLoadStep = 1;
    g_BattleModelFiles[ENEMY_MODEL_FILE + 1] = (BattleModelFile*)(size + (u8*)g_BattleModelFiles[ENEMY_MODEL_FILE]);
    if (g_BattleEnemyModelFiles.count >= 2) {
        SysCdromStartLoadLzs(g_BattleEnemyFiles[g_BattleEnemyModelFiles.modelIds[1] * 2 + FILE_SECTOR],
                             g_BattleEnemyFiles[g_BattleEnemyModelFiles.modelIds[1] * 2 + FILE_SIZE],
                             BATTLE_LOAD_BUFFER, BattleLoadThirdEnemy);
        BattleCdromReadChain();
    }
}

void BattleLoadSecondPlayer(void) {
    g_BattleModelFiles[g_BattlePlayerModelFiles[0].actor] =
        (BattleModelFile*)(g_BattlePlayerModelData + g_BattlePlayerModelFiles[0].actor * PLAYER_MODEL_SIZE);
    BattleLoadPlayerTexture(g_BattlePlayerModelFiles[0].actor);
    BattleLoadPlayerModel(g_BattlePlayerModelFiles[0].actor);
    if (g_BattlePlayerModelFiles[1].file != NO_PLAYER_MODEL_FILE) {
        SysCdromStartLoadLzs(g_BattlePlayerFiles[g_BattlePlayerModelFiles[1].file * 2 + FILE_SECTOR],
                             g_BattlePlayerFiles[g_BattlePlayerModelFiles[1].file * 2 + FILE_SIZE], BATTLE_LOAD_BUFFER,
                             BattleLoadThirdPlayer);
        BattleCdromReadChain();
    } else {
        g_BattleLoadStep = 3;
    }
}

void BattleLoadThirdPlayer(void) {
    g_BattleModelFiles[g_BattlePlayerModelFiles[1].actor] =
        (BattleModelFile*)(g_BattlePlayerModelData + g_BattlePlayerModelFiles[1].actor * PLAYER_MODEL_SIZE);
    BattleLoadPlayerTexture(g_BattlePlayerModelFiles[1].actor);
    BattleLoadPlayerModel(g_BattlePlayerModelFiles[1].actor);
    if (g_BattlePlayerModelFiles[2].file != NO_PLAYER_MODEL_FILE) {
        SysCdromStartLoadLzs(g_BattlePlayerFiles[g_BattlePlayerModelFiles[2].file * 2 + FILE_SECTOR],
                             g_BattlePlayerFiles[g_BattlePlayerModelFiles[2].file * 2 + FILE_SIZE], BATTLE_LOAD_BUFFER,
                             BattleLoadPlayerFinish);
        BattleCdromReadChain();
    } else {
        g_BattleLoadStep = 3;
    }
}

void BattleLoadPlayerFinish(void) {
    g_BattleModelFiles[g_BattlePlayerModelFiles[2].actor] =
        (BattleModelFile*)(g_BattlePlayerModelData + g_BattlePlayerModelFiles[2].actor * PLAYER_MODEL_SIZE);
    BattleLoadPlayerTexture(g_BattlePlayerModelFiles[2].actor);
    BattleLoadPlayerModel(g_BattlePlayerModelFiles[2].actor);
    g_BattleLoadStep = 3;
}

void BattleLoadFirstPlayer(void) {
    BattleSetLoadTimToVram(BATTLE_LOAD_BUFFER, 0, 0, 0);
    SysCdromStartLoadLzs(g_BattlePlayerFiles[g_BattlePlayerModelFiles[0].file * 2 + FILE_SECTOR],
                         g_BattlePlayerFiles[g_BattlePlayerModelFiles[0].file * 2 + FILE_SIZE], BATTLE_LOAD_BUFFER,
                         BattleLoadSecondPlayer);
    BattleCdromReadChain();
}

void BattleLoadSeffects(void) {
    BattleSelectPlayerModelFiles();
    g_BattleModelFiles[FROG_MODEL_FILE] = (BattleModelFile*)g_BattleFrogModel;
    SysCdromStartLoadLzs(LBA_SEFFECT, 0xA800, BATTLE_LOAD_BUFFER, BattleLoadFirstPlayer);
    BattleCdromReadChain();
}

void BattleEnemyInitBonesAndAnims(void) {
    BattleEnemyModelsUpdateBonesPosClut();
    BattleInitModelsAnimAndColor(START_ENEMY, NUM_BATTLE_ACTOR);
    BattleEnemyPlayInitAnims();
}

void BattlePlayersInitBonesAndAnims(void) {
    s32 i;

    BattlePlayerModelsUpdateBonesPos();
    BattleInitModelsAnimAndColor(0, NUM_PARTY);
    BattleInitModelsAnimAndColor(3, 3);
    if (g_BattleData.activeEncounter.setup.stageID == STAGE_ID_NO_SHADOWS) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            g_BattleModels[i].specialFlags |= BATTLE_MODEL_NO_SHADOW;
        }
    }
}

void BattleResetState(void) {
    s32 i;

    g_BattlePhase = BATTLE_PHASE_LOAD_ENEMIES;
    g_BattleGraphReset = 0;
    g_BattleScreenFadeActive = 0;
    g_BattleActorsReady = 1;
    g_BattleCameraVariant = 0;
    g_BattleCameraReturning = 1;
    g_BattleQueue1Index = 0;
    g_BattleSkipScreenClear = 0;
    g_BattleIndexedImpactCount = 0;
    g_BattleActingSlot = 0;
    g_BattleHitActor = 0;
#ifndef RETAIL_JP
    g_BattleEnemyMarkerHiddenOnce = 0;
    g_BattleEnemyMarkerHidden = 0;
#endif
    g_BattleMenuLocked = 0;
    g_BattleVictoryHandled = 0;
    g_BattleEndMode8Handled = 0;
    g_BattleEndMode1Handled = 0;
    g_BattleGameOverMusicStarted = 0;
    g_BattleMoveDelay = 0;
    g_BattleLimitReadyMaskCopy = 0;
    g_BattleStageHideFlags = 0;
    for (i = 0; i < LEN(g_BattleModels); i++) {
        g_BattleModels[i].ready = 1;
    }
    for (i = 0; i < NUM_PARTY; i++) {
        g_BattlePartyShownStatusMasks[i] = 0;
    }
    g_BattleModels[g_BattleActingSlot].attackEffectId = 0;
    g_BattleModelFadeFrames = 14;
    g_BattleActionQueue[g_BattleQueue1Index].cameraId = CAM_SCRIPT_OPENING;
    BattleCallbacksReset();
    BattleResetMessages();
}

// Counts an enemy type of the encounter if any enemy of the formation is of it.
s32 BattleCheckEnemyTypeUsed(s32 enemyType) {
    s32 i;

    for (i = 0; i < NUM_ENEMY; i++) {
        if (g_BattleData.activeEncounter.formation[i].enemyTypeIndex == enemyType) {
            g_BattleEnemyModelFiles.count++;
            return 0;
        }
    }
    return -1;
}

void BattleSetupEnemyModelFiles(void) {
    s32 i;
    s32 empty;
    s32 last;
    BattleEnemyModelMapping* enemy;

    g_BattleCameraPlacement = 0;
    g_BattleEnemyModelFiles.count = 0;
    g_BattleSetupType = g_BattleData.activeEncounter.setup.type;
    g_BattleOpeningCamera = g_BattleData.activeEncounter.setup.cameraID;
    for (i = 0; i < NUM_ENEMY_TYPES; i++) {
        if (BattleCheckEnemyTypeUsed(i) == -1) {
            g_BattleEnemyModelFiles.modelIds[i] = -1;
        } else {
            g_BattleEnemyModelFiles.modelIds[i] = g_BattleData.activeEncounter.enemyModelIDs[i] + 20;
        }
    }
    g_BattleEnemyModelFiles.enemyCount = 0;
    for (i = 0; i < NUM_ENEMY; i++) {
        if (g_BattleData.activeEncounter.formation[i].enemyTypeIndex != -1) {
            g_BattleEnemyModelFiles.enemyCount++;
        }
    }
    for (i = 0; i < NUM_ENEMY; i++) {
        g_BattleEnemyModelFiles.enemies[i].modelIndex = g_BattleData.activeEncounter.formation[i].enemyTypeIndex;
        g_BattleEnemyModelFiles.enemies[i].position.vx = g_BattleData.activeEncounter.formation[i].x;
        g_BattleEnemyModelFiles.enemies[i].position.vy = g_BattleData.activeEncounter.formation[i].y;
        g_BattleEnemyModelFiles.enemies[i].position.vz = g_BattleData.activeEncounter.formation[i].z;
        g_BattleEnemyModelFiles.enemies[i].flags = g_BattleData.activeEncounter.formation[i].flags;
    }
    if (g_BattleEnemyModelFiles.modelIds[0] == -1) {
        enemy = g_BattleEnemyModelFiles.enemies;
        for (i = 0; i < NUM_ENEMY; i++) {
            if (enemy->modelIndex != -1) {
                enemy->modelIndex--;
            }
            enemy++;
        }
    }
    if (g_BattleEnemyModelFiles.modelIds[1] == -1) {
        enemy = g_BattleEnemyModelFiles.enemies;
        for (i = 0; i < NUM_ENEMY; i++) {
            if (enemy[i].modelIndex != -1) {
                if (enemy[i].modelIndex != 0) {
                    enemy[i].modelIndex--;
                }
            }
        }
    }
    for (i = 0; i < NUM_ENEMY_TYPES; i++) {
        empty = g_BattleEnemyModelFiles.modelIds[0];
        if (empty == -1) {
            g_BattleEnemyModelFiles.modelIds[0] = g_BattleEnemyModelFiles.modelIds[1];
            g_BattleEnemyModelFiles.modelIds[1] = g_BattleEnemyModelFiles.modelIds[2];
            g_BattleEnemyModelFiles.modelIds[2] = empty;
        }
    }
    for (i = 0; i < 2; i++) {
        if (g_BattleEnemyModelFiles.modelIds[1] == -1) {
            last = g_BattleEnemyModelFiles.modelIds[2];
            g_BattleEnemyModelFiles.modelIds[2] = g_BattleEnemyModelFiles.modelIds[1];
            g_BattleEnemyModelFiles.modelIds[1] = last;
        }
    }
    for (i = 0; i < NUM_ENEMY; i++) {
        if (g_BattleEnemyModelFiles.enemies[i].modelIndex != -1) {
            g_BattleEnemyModelFiles.enemies[i].modelIndex += ENEMY_MODEL_FILE;
        }
    }
}

void BattleInitStageTransforms(void) {
    s32 i;
    BattleStageLayout* layout;

    g_BattleStageTimers[0] = 0;
    g_BattleStageTimers[1] = 16;
    g_BattleWorldView.u.trans.vz = 0;
    g_BattleWorldView.u.trans.vy = 0;
    g_BattleWorldView.u.trans.vx = 0;
    g_BattleWorldView.rot.vz = 0;
    g_BattleWorldView.rot.vy = 0;
    g_BattleWorldView.rot.vx = 0;
    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
        g_BattleStageBones[i].rot.vx = g_BattleStageBones[i].rot.vy = g_BattleStageBones[i].rot.vz = 0;
        g_BattleStageBones[i].trans.vx = g_BattleStageBones[i].trans.vy = g_BattleStageBones[i].trans.vz = 0;
    }
    BattleBoneSetParentMatrix(&g_BattleWorldView.m, g_BattleStageBones);
    layout = (BattleStageLayout*)(g_BattleStage.bytes + g_BattleStage.header.offsets[0]);
    switch (layout->type) {
    case STAGE_TYPE_ELEVATOR:
        BattleBoneSetParentMatrix(&g_BattleWorldView.m, &g_BattleStageBones[1]);
        BattleBoneSetParentMatrix(&g_BattleWorldView.m, &g_BattleStageBones[2]);
        BattleBoneSetParentMatrix(&g_BattleWorldView.m, &g_BattleStageBones[3]);
        BattleBoneSetParentMatrix(&g_BattleWorldView.m, &g_BattleStageBones[4]);
        g_BattleStageBones[4].trans.vy = 12500;
        break;
    case STAGE_TYPE_MOVING:
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            BattleBoneSetParentMatrix(&g_BattleWorldView.m, &g_BattleStageBones[i]);
        }
        g_BattleStageBones[2].trans.vz = 30000;
        g_BattleStageBones[3].trans.vz = 20000;
        g_BattleStageBones[4].trans.vz = 10000;
        g_BattleStageBones[6].trans.vz = -10000;
        g_BattleStageBones[7].trans.vz = -20000;
        g_BattleStageBones[5].trans.vz = 0;
        g_BattleStageBones[8].trans.vz = 25536;
        break;
    case STAGE_TYPE_SPINNING:
        BattleBoneSetParentMatrix(&g_BattleWorldView.m, &g_BattleStageBones[6]);
        BattleBoneSetParentMatrix(&g_BattleWorldView.m, &g_BattleStageBones[5]);
        BattleBoneSetParentMatrix(&g_BattleWorldView.m, &g_BattleStageBones[4]);
        /* fallthrough */
    case STAGE_TYPE_TURNING:
        BattleBoneSetParentMatrix(&g_BattleWorldView.m, &g_BattleStageBones[1]);
        BattleBoneSetParentMatrix(&g_BattleWorldView.m, &g_BattleStageBones[2]);
        BattleBoneSetParentMatrix(&g_BattleWorldView.m, &g_BattleStageBones[3]);
        break;
    }
    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
        g_BattleModels[i].rootTrans.vx = g_BattleModels[i].rootTrans.vy = g_BattleModels[i].rootTrans.vz = 0;
        g_BattleActorStates[i].textureScriptId = 0;
    }
    g_BattleStageFarColor.cd = 31;
    g_BattleStageFarColor.b = 0;
    g_BattleStageFarColor.g = 0;
    g_BattleStageFarColor.r = 0;
    g_BattleStageFade = 0;
    if (g_BattleData.activeEncounter.setup.stageID == STAGE_ID_RAIN) {
        BattleInitRain();
    }
}

void BattlePlayerModifyDefaultPosByFormation(void) {
    s32 i;

    for (i = 0; i < NUM_PARTY; i++) {
        if (g_BattleData.actors[i].backRow & 1) {
            if (g_BattlePartyRotations[g_BattleSetupType][i] == 0) {
                g_BattlePartyPositions[g_BattleSetupType][i].vz += BACK_ROW_DISTANCE;
            } else {
                g_BattlePartyPositions[g_BattleSetupType][i].vz -= BACK_ROW_DISTANCE;
            }
        }
    }
}

// Turns the party members to face the way their formation does.
void BattlePlayerSetDefaultRot(void) {
    s32 i;

    for (i = 0; i < NUM_PARTY; i++) {
        g_BattleModels[i].defaultRotY = g_BattlePartyRotations[g_BattleSetupType][i];
        if (g_BattleSetupType == SETUP_BACK_ATTACK) {
            g_BattleModels[i].rootRot.vy = 0;
#ifndef RETAIL_JP
        } else if (g_BattleParams.sceneId == 0x3D6) {
            g_BattleModels[i].defaultRotY = g_BattleModels[i].rootRot.vy = 0;
#endif
        } else {
            g_BattleModels[i].rootRot.vy = g_BattlePartyRotations[g_BattleSetupType][i];
        }
        g_BattleModels[i].rootRot.vx = g_BattleModels[i].rootRot.vz = 0;
    }
}
