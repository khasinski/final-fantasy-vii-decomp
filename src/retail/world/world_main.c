//! PSYQ=3.3 CC1=2.6.3
#include "world_private.h"

#define SOFT_RESET_BUTTONS (PAD_START | PAD_SELECT | PAD_R1 | PAD_R2 | PAD_L1 | PAD_L2)
#define FIRST_FRAME (-15) // the script and the camera settle before the player gets control

#ifdef RETAIL_JP
#define STORY_STAGE() WorldGetDataFile()
#define IS_LATE_STAGE() (((u32)(WorldGetDataFile() - 1) >> 1) & 1)
#else
#define STORY_STAGE() stage
#define IS_LATE_STAGE() (stage == 3 || stage == 4 || stage == 6 || stage == 8)
#endif

#define DIVE_SPEED 20
#define DANCE_STEPS 30
#define SEA_LEVEL (-3000)
#define SINK_LIMIT 200

enum { MODEL_SUBMARINE_MASK = 0x2000 };
enum { LAST_WORLD_WITH_RUNNING_MUSIC = 6 };

extern FieldScriptHeader g_WorldMessages[];
extern u32 g_WorldScript[];
extern s16 g_WorldAreaNames[]; // the number of the names and their offsets
extern s32 g_WorldCameraTiltSpeed;
extern s32 g_WorldCameraTransitionDistance;
extern s32 g_WorldCameraTurnSpeed;
extern s32 g_WorldCameraZoomSpeed;
extern s32 g_WorldChocoboKind;
extern s32 g_WorldDanceSteps;
extern s32 g_WorldDiveSpeed;
extern DR_MODE g_WorldWaitDrawModes[2];
extern SPRT g_WorldWaitSprites[2];
extern s32 g_WorldWaitState;
extern s32 g_WorldWaitTime;

s32 WorldGetSavedMap(void);
s32 WorldGetDataFile(void);
void WmLoadTxzDataAndInit(s32 file);
void WorldStopSounds(void);
void WorldUseLateMap(s32 late);
void WmUiMapCreate(void);
void WmUiMapUpdate(s16 angle);
void InitWorldState(void);
void WmReadSavemap(s32* source, s32* entrance, s32 isNotSnow);
void UpdateFogRanges(void);
void WorldPrimitivesInit(void);
void WorldMutexInit(void);
void WorldLightInit(void);
void WmFadeInit(void);
void WorldTrackInit(void);
void WorldEncounterInit(void);
void WmDialogsInit(FieldScriptHeader* messages);
void WorldZolomInit(void);
void WmInitOverlayTexturePrims(void);
void InitEffectPool(void);
void WorldActorsResetKawai(void);
void WorldPlayerEnterInit(void);
void WmScriptInitVariables(u32* script);
void WmScriptRunAll(void);
void WorldRestoreVehicle(void);
void WorldPlayerStepForward(s32 distance);
void WmSetPcEntityY(s32 y);
void WorldLoadFirstBlocks(void);
s32 WmGetCurrentMusicTrack(void);
void WmPlayCurrentMusicTrack(void);
void WmHandleButtons(void);
void WmPrepareForRender(void);
void WmPrepareEntities(void);
void WmUpdateLightingFromPoints(VECTOR* position);
void WmCalcViewMatrix(s16 angle);
void WmUpdateStreamingAndCamera(s16 angle, s32 load);
void UpdateSurfaceEffect(void);
void WorldCameraUpdateTilt(void);
void WmDialogUpdate(void);
void WmUpdateAmbientSoundTimers(void);
s32 WmGetPcEntityOriginalY(void);
void WmUpdateSkyboxOverlayVertexes(s16 angle);
void WorldHorizonDraw(s16 angle);
void WmFadeRender(void);
void WmUiMapUpdate(s16 angle);
void UpdateWorldMode(void);
void WorldDrawActors(void);
void WmUpdateEffects(void);
void WmUpdateZolom(void);
void WorldUpdateLoading(void);
void WorldUpdateEncounter(void);
void WmRenderAll(s16 skipped);
s32 WmScriptIsAnyScriptRuns(void);
void WmAbortMapLoadingWrapper(void);
void WorldGetExit(s32* exit, s32* target, s32* flags);

s32 WmFadeIsStopped(void);
void WmSetFadeIn(s32 speed, s32 kind);
void WmSetFieldToLoad(s32 field);
void WmUpdateWorldState(void);
void WorldStopDrawing(void);
void WorldUpdateParty(void);
void WorldExitToBattle(s32 scene);
void WorldExitToTitle(void);
void WorldResetStepsAfterEntering(void);

void WmSubmarineFloatToPlanet(void) {
    g_WorldState = WORLD_STATE_SURFACING;
    g_WorldDiveSpeed = DIVE_SPEED;
    WmSetFieldToLoad(0);
    WmFadeOut(0, 0);
    WmSetFadeOut(16, 1);
}

void WmSubmarineSubmergeUnderwater(void) {
    g_WorldState = WORLD_STATE_SINKING;
    g_WorldDiveSpeed = -DIVE_SPEED;
    WmSetFieldToLoad(0);
    WmFadeOut(0, 0);
    WmSetFadeOut(16, 1);
}

void WmRequestFieldLoad(s32 field) {
    WmSetFieldToLoad(field);
    g_WorldState = WORLD_STATE_FIELD;
}

void WorldEnterField(s32 field) {
    if (g_WorldState <= WORLD_STATE_STARTING) {
        g_WorldCameraTransition = 0;
        g_WorldCameraTransitionDistance = 0;
        g_WorldSkyVisible = 1;
        g_WorldState = WORLD_STATE_RUNNING;
    }
    if (g_WorldState == WORLD_STATE_RUNNING) {
        g_WorldState = WORLD_STATE_ENDING;
        WmFadeOut(0, 0);
        WmSetFieldToLoad(field);
    }
}

void WorldStartBattle(s32 scene) {
    if (g_WorldState <= WORLD_STATE_STARTING) {
        g_WorldCameraTransition = 0;
        g_WorldCameraTransitionDistance = 0;
        g_WorldSkyVisible = 1;
        g_WorldState = WORLD_STATE_RUNNING;
    }
    if (g_WorldState > WORLD_STATE_STARTING && g_WorldState < WORLD_STATE_ENDING) {
        if (g_BattleLock == 0) {
            g_WorldState = WORLD_STATE_ENDING;
            WmFadeOut(0, 0);
            WorldExitToBattle(scene);
            return;
        }
        g_WorldDanceSteps = DANCE_STEPS;
        WorldResetStepsAfterEntering();
    }
}

void WmResetGame(void) {
    if (g_WorldState <= WORLD_STATE_STARTING) {
        g_WorldCameraTransition = 0;
        g_WorldCameraTransitionDistance = 0;
        g_WorldSkyVisible = 1;
        g_WorldState = WORLD_STATE_RUNNING;
    }
    if (g_WorldState == WORLD_STATE_RUNNING) {
        g_WorldState = WORLD_STATE_ENDING;
        WmFadeOut(0, 0);
        WorldExitToTitle();
    }
}

s32 WmGetCamViewAndMode(void) { return (g_WorldCameraView & 3) | ((WmGetCamMode() << 2) & 0xC); }

void WmSetCamViewAndMode(s32 view) {
    WmSetCamView(view & 3);
    WmSetCamMode((view >> 2) & 3);
}

u8* WorldGetAreaName(s16 area) {
    if (area < 0) {
        return NULL;
    }
    if (area >= g_WorldAreaNames[0]) {
        return NULL;
    }
    return (u8*)g_WorldAreaNames + g_WorldAreaNames[area + 1];
}

// The sign which blinks while the blocks are read
void InitSpritePrims(void) {
    s32 i;

    g_WorldWaitState = WAIT_OFF;
    for (i = 0; i < 2; i++) {
        setSprt(&g_WorldWaitSprites[i]);
        SetDrawMode(&g_WorldWaitDrawModes[i], 0, 0, getTPage(0, 0, 576, 256), NULL);
    }
}

void WorldWaitForBlocks(s32 state) {
    switch (state) {
    case WAIT_START:
        WmFadeOut(0, 4);
        WmSetFadeOut(4, 1);
        break;
    case WAIT_END:
        WmFadeOut(1, 4);
        WmSetFadeIn(16, 1);
        state = WAIT_OFF;
        break;
    }
    g_WorldWaitState = state;
}

void UpdateFadeOverlay(void) {
    s32 slot;
    s32 vsync;

    slot = WmGetCurrRenderBufferId();
    switch (g_WorldWaitState) {
    case WAIT_START:
        if (WmFadeIsStopped() != 0) {
            g_WorldWaitState = WAIT_BLINKING;
        }
        break;
    case WAIT_BLINKING:
        vsync = VSync(-1);
        g_WorldWaitSprites[slot].v0 = ((vsync >> 2) & 0x10) - 128;
        addPrim(g_WorldOt, &g_WorldWaitSprites[slot]);
        addPrim(g_WorldOt, &g_WorldWaitDrawModes[slot]);
        if ((vsync - g_WorldWaitTime) >= 4 && (vsync - g_WorldWaitTime) <= 5) {
            g_WorldWaitState = WAIT_STILL;
        }
        g_WorldWaitTime = vsync;
        break;
    case WAIT_STILL:
        g_WorldWaitSprites[slot].v0 = 160;
        addPrim(g_WorldOt, &g_WorldWaitSprites[slot]);
        addPrim(g_WorldOt, &g_WorldWaitDrawModes[slot]);
        break;
    }
}

void WorldSetCameraTurnSpeed(s32 speed) { g_WorldCameraTurnSpeed = speed; }

void WorldSetCameraZoomSpeed(s32 speed) { g_WorldCameraZoomSpeed = speed; }

void WorldSetCameraTiltSpeed(s32 speed) { g_WorldCameraTiltSpeed = speed; }

void WorldCameraTurn(void) {
    switch (g_WorldControlMode) {
    case 0:
        g_WorldCameraTransition = 0;
        g_WorldCameraTransitionDistance = 0;
        g_WorldCameraTargetAngle += g_WorldCameraTurnSpeed;
        return;
    case 1:
        g_WorldCameraTargetAngle += g_WorldCameraTurnSpeed;
        g_WorldCameraTransitionDistance += g_WorldCameraTiltSpeed;
        if (g_WorldCameraTransitionDistance > 15000) {
            g_WorldCameraTransitionDistance = 15000;
        } else if (g_WorldCameraTransitionDistance < 1000) {
            g_WorldCameraTransitionDistance = 1000;
        }

        g_WorldCameraTransition += g_WorldCameraZoomSpeed;
        if (g_WorldCameraTransition > 1920) {
            g_WorldCameraTransition = 1920;
        } else if (g_WorldCameraTransition < 1152) {
            g_WorldCameraTransition = 1152;
        }
    }
}

void WorldSetCameraTransitionDistance(s32 distance) { g_WorldCameraTransitionDistance = distance; }

void WorldSetCameraTransition(s32 height) { g_WorldCameraTransition = height; }

void WorldSetChocoboKind(s32 kind) { g_WorldChocoboKind = kind; }

s32 WmGetChocoboKind(void) { return g_WorldChocoboKind; }

void WorldUnusedCallback(void) {}

s32 WORLD_Main(s32* source, s32* entrance, s32* flags, s32 preloadedModule) {
    VECTOR position;
#ifndef RETAIL_JP
    s32 stage;
#endif
    s32 file;
    s32 value; // the map, then the height: they share a register
    s32 difference;
    s32 height;
    s32 ground;
    s32 target;

    g_WorldState = 0;
    g_WorldPreloadedModule = preloadedModule;
    g_WorldState = 0;
    while (g_WorldState < WORLD_STATE_LEAVING) {
        if (*source != WORLD_EXIT_FIELD) {
            value = WorldGetSavedMap();
        } else {
            value = WORLD_MAP_UNDERWATER;
            if (g_WorldState != 6) {
                if (*entrance != 30 && *entrance != 31 && *entrance != 42 && *entrance != 56) {
                    value = WORLD_MAP_OVERWORLD;
                    if (g_WorldState != 7) {
                        value = -(*entrance >= 60) & WORLD_MAP_SNOW;
                    }
                }
            }
        }
        g_WorldMapId = value;
#ifndef RETAIL_JP
        stage = WorldGetDataFile();
#endif
        if (*source == WORLD_EXIT_FIELD && (u32)(*entrance - 36) < 4) {
            WmLoadTxzDataAndInit(STORY_STAGE() > 0 ? 10 : 9);
        } else {
            file = g_WorldMapId == WORLD_MAP_OVERWORLD ? STORY_STAGE() : (u16)g_WorldMapId + 9;
            file <<= 16;
            WmLoadTxzDataAndInit(file >> 16);
        }
        WorldStopSounds();
        WorldUseLateMap(IS_LATE_STAGE());
        g_WorldCameraView = 0;
        WmUiMapCreate();
        InitWorldState();
        WmReadSavemap(source, entrance, g_WorldMapId != WORLD_MAP_SNOW);
        if (g_WorldMapId == WORLD_MAP_UNDERWATER) {
            WmSetCamView(2);
        }
        g_WorldCameraRotation = 0;
        UpdateFogRanges();
        WorldPrimitivesInit();
        WorldMutexInit();
        WorldLightInit();
        WmFadeInit();
        WorldTrackInit();
        WorldEncounterInit();
        WorldSetEncounters(1);
        InitSpritePrims();
        WmDialogsInit(g_WorldMessages);
        WorldZolomInit();
        WmInitOverlayTexturePrims();
        InitEffectPool();
        WorldActorsResetKawai();
        WorldPlayerEnterInit();
        WmSetMusicVolume(127);
        WmScriptInitVariables(g_WorldScript);
        WorldStartEvent(0);
        WmScriptRunAll();
        g_WorldFlightCeiling = WmGetModelIdFromPcEntity() == MODEL_HIGHWIND ? HIGHWIND_CEILING : OVERWORLD_CEILING;
        if (*source == WORLD_EXIT_BATTLE || *source == WORLD_EXIT_MENU || g_WorldState == 6 || g_WorldState == 7) {
            WorldRestoreVehicle();
            if (g_WorldState == 6 || g_WorldState == 7) {
#ifdef RETAIL_JP
                WorldPlayerStepForward(2500);
#else
                WorldPlayerStepForward(3000);
#endif
            }
        }
        if (g_WorldMapId == WORLD_MAP_UNDERWATER) {
            WorldPlayerSetHidden(1);
            WmSetPcEntityY(SEA_LEVEL);
        }
        WorldLoadFirstBlocks();
        WmGetModelDataByModelId(WmGetPcCharModelIdFromParty());
        if (WmGetCurrentMusicTrack() < 6) {
            WorldSetMusicForced(1);
        }
        if (WmGetCurrentMusicTrack() != 0) {
            WmPlayCurrentMusicTrack();
        } else {
            PlayMusicTrack(1);
        }
        WmHandleButtons();
        g_WorldState = FIRST_FRAME;
        while (g_WorldState < 6) {
            WmPrepareForRender();
            g_WorldTiltInput = 0;
            WmPrepareEntities();
            WmGetPosFromPcEntity(&position);
            difference = DISTANCE(position.vy, g_WorldGroundHeight);
            if (g_WorldControlMode != 2) {
                if (WmIsPcEntityMoving() || difference > 200) {
                    target = (g_WorldGroundHeight * 7 + position.vy) >> 3;
                } else if (difference > 50) {
                    target = position.vy <= g_WorldGroundHeight ? g_WorldGroundHeight - 50 : g_WorldGroundHeight + 50;
                } else {
                    target = position.vy;
                }
                value = target;
                g_WorldGroundHeight = value;
            }
            WmHandleButtons();
            WorldCameraTurn();
            WmGetPosFromPcEntity(&position);
            WmUpdateLightingFromPoints(&position);
            WmScriptRunAll();
            WmCalcViewMatrix(g_WorldCameraAngle);
            WmUpdateStreamingAndCamera(g_WorldCameraAngle, 1);
            UpdateSurfaceEffect();
            WorldCameraUpdateTilt();
            WmUpdateWorldState();
            if (g_WorldState < WORLD_STATE_LEAVING) {
                WmDialogUpdate();
            }
            WmUpdateAmbientSoundTimers();
            if ((g_WorldCameraView == 3 && g_WorldBoarding == 0) ||
                (g_WorldMapId == WORLD_MAP_UNDERWATER && WorldPlayerIsReady())) {
                WmGetPosFromPcEntity(&position);
                height = WmGetPcEntityOriginalY();
                ground = height + 200;
                g_WorldCanRise = ground < position.vy;
                if (!g_WorldCanRise && !g_WorldBoarding) {
                    if (WmIsPcEntityModelInMask(MODEL_SUBMARINE_MASK)) {
                        WmSetPcEntityY(ground > SEA_LEVEL ? SEA_LEVEL : ground);
                    } else if (WmGetModelIdFromPcEntity() == MODEL_HIGHWIND || height < 2000) {
                        WmSetPcEntityY(ground);
                    } else {
                        WorldPlayerStepBack();
                    }
                }
            }
            WmUpdateSkyboxOverlayVertexes(g_WorldCameraAngle);
            WorldHorizonDraw(g_WorldCameraAngle);
            UpdateFadeOverlay();
            WmFadeRender();
            if (g_WorldState < WORLD_STATE_LEAVING && g_WorldMapId != WORLD_MAP_SNOW) {
                WmUiMapUpdate(g_WorldCameraAngle);
            }
            WorldPlayerEnter(0);
            UpdateWorldMode();
            SetGeomScreen(g_WorldScreenDistance);
            if (g_WorldState >= 0) {
                WorldDrawActors();
            }
            WmUpdateEffects();
            WmUpdateZolom();
            WorldUpdateLoading();
            if (g_WorldState == WORLD_STATE_RUNNING) {
                WorldUpdateEncounter();
            }
            WmRenderAll(g_WorldFrameSteps == 1 ? g_WorldFrameSteps - 1 : g_WorldFrameSteps);
            if ((InputReadPadsRaw() & SOFT_RESET_BUTTONS) == SOFT_RESET_BUTTONS) {
                WmResetGame();
            }
        }
        WorldStartEvent(1);
        while (WmScriptIsAnyScriptRuns()) {
            WmScriptRunAll();
        }
        WmAbortMapLoadingWrapper();
        WorldGetExit(source, entrance, flags);
        if (*source == WORLD_EXIT_BATTLE) {
            WmAddMutexPriority(3);
            WorldUpdateParty();
        }
        WorldStopSounds();
        while (DrawSync(1)) {
        }
        WorldStopDrawing();
    }
    return WmGetCurrRenderBufferId();
}
