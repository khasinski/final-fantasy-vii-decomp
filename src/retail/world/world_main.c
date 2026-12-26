//! PSYQ=3.3 CC1=2.6.3
#include "world_private.h"
#include <libetc.h>

#define FIRST_FRAME (-15) // the scripts and the camera settle before the picture is shown
#define TILT_ON 0x80 // of the average, which reaches 249 when the input stays 1
#define TILT_DELAY 15 // frames
#define TILT_STEP 5
#define TILT_MAX 350

#ifdef RETAIL_JP
#define STORY_STAGE() WorldGetDataFile()
#define IS_REFITTED_STAGE() (((u32)(WorldGetDataFile() - 1) >> 1) & 1)
#else
#define STORY_STAGE() stage
#define IS_REFITTED_STAGE() (stage == 3 || stage == 4 || stage == 6 || stage == 8)
#endif

#define DIVE_SPEED 20
#define SKIPPED_BATTLE_FRAMES 30 // the player is drawn twice as near, then the music of before returns

extern FieldScriptHeader g_WorldMessages[];
extern u32 g_WorldScript[];
typedef union {
    s16 offsets[1];
    u8 bytes[1];
} WorldMessageTable;

extern WorldMessageTable g_WorldMessageFile; // the number of the messages and their offsets
extern DR_MODE g_WorldWaitDrawModes[2];
extern SPRT g_WorldWaitSprites[2];
extern s32 g_WorldWaitState;
extern s32 g_WorldWaitTime;
extern s32 g_WorldTiltOn;
extern s32 g_WorldTiltMoving;
extern s32 g_WorldTiltWasOn;
extern s32 g_WorldTiltAverage;
extern s32 g_WorldTiltDelay;
extern s32 g_WorldTiltFrames;

s32 WorldGetSavedMap(void);
s32 WorldGetDataFile(void);
void WmLoadTxzDataAndInit(s32 file);
void WorldStopSounds(void);
void WorldSetHighwindRefitted(s32 on);
void WmUiMapCreate(void);
void WmUiMapUpdate(s16 angle);
void WorldMapLoadingInit(void);
void WmReadSavemap(s32* exit, s32* field, s32 isNotSnow);
void WorldUpdateCameraAndFog(void);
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
void WmScriptRunAll(void);
void WorldRestoreVehicle(void);
void WorldPlayerStepForward(s32 distance);
void WorldLoadFirstBlocks(void);
void WmPlayCurrentMusicTrack(void);
void WmHandleButtons(void);
void WmPrepareEntities(void);
void WmUpdateLightingFromPoints(VECTOR* position);
void WmCalcViewMatrix(s16 angle);
void WmUpdateStreamingAndPlayer(s16 angle, s32 isDrawn);
void WorldUpdateGroundEvent(void);
void WmDialogUpdate(void);
void WorldBridgesUpdate(void);
void WmUpdateSkyboxOverlayVertexes(s16 angle);
void WorldHorizonDraw(s16 angle);
void WmFadeRender(void);
void WorldTrackRun(void);
void WorldDrawActors(void);
void WmUpdateEffects(void);
void WmUpdateZolom(void);
void WorldUpdateLoading(void);
void WorldUpdateEncounter(void);
void WmRenderAll(s16 frames);
s32 WmScriptIsAnyScriptRuns(void);
void WmAbortMapLoadingWrapper(void);
void WorldGetExit(s32* exit, s32* field, s32* battle);

void WmSetFieldToLoad(s32 field);
void WmUpdateWorldState(void);
void WorldStopDrawing(void);
void WorldUpdateParty(void);
void WorldSetBattleToLoad(s32 scene);
void WorldExitToTitle(void);

// Tilts the camera when the ground hides the player for a while, and back when it does not. WorldDrawTriangles sets the
// input for a near triangle around the point 160, 160 of the screen
void WorldCameraUpdateTilt(void) {
    if (g_WorldState == WORLD_STATE_RUNNING && g_WorldMapId != WORLD_MAP_UNDERWATER) {
        g_WorldTiltAverage = (g_WorldTiltAverage * 7 + (g_WorldTiltInput << 8)) >> 3;
        g_WorldTiltOn = g_WorldTiltAverage > TILT_ON;
        g_WorldTiltFrames = g_WorldTiltOn ? g_WorldTiltFrames + 1 : 0;
        if (g_WorldTiltWasOn != g_WorldTiltOn) {
            g_WorldTiltMoving = 0;
            g_WorldTiltDelay = TILT_DELAY;
        }
        if (WmIsPcEntityMoving() || g_WorldTiltFrames >= TILT_DELAY) {
            if (g_WorldTiltDelay-- < 0) {
                g_WorldTiltMoving = 1;
            }
        }
        if (g_WorldTiltMoving) {
            if (g_WorldTiltOn) {
                if (g_WorldCameraTilt > -TILT_MAX) {
                    g_WorldCameraTilt -= TILT_STEP;
                }
            } else if (g_WorldCameraTilt < 0) {
                g_WorldCameraTilt += TILT_STEP;
            }
        }
        g_WorldTiltWasOn = g_WorldTiltOn;
    }
}

void WmSubmarineFloatToPlanet(void) {
    g_WorldState = WORLD_STATE_SURFACING;
    g_WorldDiveSpeed = DIVE_SPEED;
    WmSetFieldToLoad(0);
    WorldSetInputOn(0, INPUT_OFF_LEAVING);
    WmSetFadeOut(16, FADE_BLACK);
}

void WmSubmarineSubmergeUnderwater(void) {
    g_WorldState = WORLD_STATE_SINKING;
    g_WorldDiveSpeed = -DIVE_SPEED;
    WmSetFieldToLoad(0);
    WorldSetInputOn(0, INPUT_OFF_LEAVING);
    WmSetFadeOut(16, FADE_BLACK);
}

// Starts the map again, as if the player came from this field
void WorldRestartFromField(s32 field) {
    WmSetFieldToLoad(field);
    g_WorldState = WORLD_STATE_FIELD;
}

void WorldEnterField(s32 field) {
    if (g_WorldState <= WORLD_STATE_STARTING) {
        g_WorldCameraTransitionPitch = 0;
        g_WorldCameraTransitionDistance = 0;
        g_WorldSkyVisible = 1;
        g_WorldState = WORLD_STATE_RUNNING;
    }
    if (g_WorldState == WORLD_STATE_RUNNING) {
        g_WorldState = WORLD_STATE_ENDING;
        WorldSetInputOn(0, INPUT_OFF_LEAVING);
        WmSetFieldToLoad(field);
    }
}

void WorldStartBattle(s32 scene) {
    if (g_WorldState <= WORLD_STATE_STARTING) {
        g_WorldCameraTransitionPitch = 0;
        g_WorldCameraTransitionDistance = 0;
        g_WorldSkyVisible = 1;
        g_WorldState = WORLD_STATE_RUNNING;
    }
    if (g_WorldState > WORLD_STATE_STARTING && g_WorldState < WORLD_STATE_ENDING) {
        if (g_BattleLock == 0) {
            g_WorldState = WORLD_STATE_ENDING;
            WorldSetInputOn(0, INPUT_OFF_LEAVING);
            WorldSetBattleToLoad(scene);
            return;
        }
        g_WorldSkippedBattleFrames = SKIPPED_BATTLE_FRAMES;
        WorldResetStepsAfterEntering();
    }
}

void WmResetGame(void) {
    if (g_WorldState <= WORLD_STATE_STARTING) {
        g_WorldCameraTransitionPitch = 0;
        g_WorldCameraTransitionDistance = 0;
        g_WorldSkyVisible = 1;
        g_WorldState = WORLD_STATE_RUNNING;
    }
    if (g_WorldState == WORLD_STATE_RUNNING) {
        g_WorldState = WORLD_STATE_ENDING;
        WorldSetInputOn(0, INPUT_OFF_LEAVING);
        WorldExitToTitle();
    }
}

s32 WmGetCamViewAndMode(void) { return (g_WorldCameraView & 3) | ((WmUiMapGetMode() << 2) & 0xC); }

void WmSetCamViewAndMode(s32 view) {
    WmSetCamView(view & 3);
    WmUiMapSetMode((view >> 2) & 3);
}

u8* WorldGetAreaName(s16 area) {
    if (area < 0) {
        return NULL;
    }
    if (area >= g_WorldMessageFile.offsets[0]) {
        return NULL;
    }
    return &g_WorldMessageFile.bytes[g_WorldMessageFile.offsets[area + 1]];
}

// The sign which blinks while the blocks are read
void WorldInitWaitSign(void) {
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
        WorldSetInputOn(0, INPUT_OFF_LOADING);
        WmSetFadeOut(4, FADE_BLACK);
        break;
    case WAIT_END:
        WorldSetInputOn(1, INPUT_OFF_LOADING);
        WmSetFadeIn(16, FADE_BLACK);
        state = WAIT_OFF;
        break;
    }
    g_WorldWaitState = state;
}

void WorldDrawWaitSign(void) {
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

void WorldSetCameraTiltSpeed(s32 speed) { g_WorldCameraTiltSpeed = speed; }

void WorldSetCameraZoomSpeed(s32 speed) { g_WorldCameraZoomSpeed = speed; }

void WorldCameraUpdateTransition(void) {
    switch (g_WorldControlMode) {
    case CONTROL_PLAYER:
        g_WorldCameraTransitionPitch = 0;
        g_WorldCameraTransitionDistance = 0;
        g_WorldCameraTargetAngle += g_WorldCameraTurnSpeed;
        return;
    case CONTROL_CAMERA_MOVES:
        g_WorldCameraTargetAngle += g_WorldCameraTurnSpeed;
        g_WorldCameraTransitionDistance += g_WorldCameraZoomSpeed;
        if (g_WorldCameraTransitionDistance > 15000) {
            g_WorldCameraTransitionDistance = 15000;
        } else if (g_WorldCameraTransitionDistance < 1000) {
            g_WorldCameraTransitionDistance = 1000;
        }

        g_WorldCameraTransitionPitch += g_WorldCameraTiltSpeed;
        if (g_WorldCameraTransitionPitch > 1920) {
            g_WorldCameraTransitionPitch = 1920;
        } else if (g_WorldCameraTransitionPitch < 1152) {
            g_WorldCameraTransitionPitch = 1152;
        }
    }
}

void WorldSetCameraTransitionDistance(s32 distance) { g_WorldCameraTransitionDistance = distance; }

void WorldSetCameraTransitionPitch(s32 pitch) { g_WorldCameraTransitionPitch = pitch; }

void WorldSetChocoboKind(s32 kind) { g_WorldChocoboKind = kind; }

s32 WmGetChocoboKind(void) { return g_WorldChocoboKind; }

// Never called
void WorldUnusedCallback(void) {}

s32 WORLD_Main(s32* source, s32* entrance, s32* battle, s32 preloadedTextures) {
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

    g_WorldState = WORLD_STATE_STARTING;
    g_WorldPreloadedTextures = preloadedTextures;
    g_WorldState = WORLD_STATE_STARTING;
    while (g_WorldState < WORLD_STATE_LEAVING) {
        if (*source != WORLD_EXIT_FIELD) {
            value = WorldGetSavedMap();
        } else {
            value = WORLD_MAP_UNDERWATER;
            if (g_WorldState != WORLD_STATE_UNDERWATER) {
                if (*entrance != 30 && *entrance != 31 && *entrance != 42 && *entrance != 56) {
                    value = WORLD_MAP_OVERWORLD;
                    if (g_WorldState != WORLD_STATE_SURFACE) {
                        value = *entrance >= 60 ? WORLD_MAP_SNOW : WORLD_MAP_OVERWORLD;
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
        WorldSetHighwindRefitted(IS_REFITTED_STAGE());
        g_WorldCameraView = VIEW_HIGH;
        WmUiMapCreate();
        WorldMapLoadingInit();
        WmReadSavemap(source, entrance, g_WorldMapId != WORLD_MAP_SNOW);
        if (g_WorldMapId == WORLD_MAP_UNDERWATER) {
            WmSetCamView(VIEW_BEHIND);
        }
        g_WorldCameraRotation = 0;
        WorldUpdateCameraAndFog();
        WorldPrimitivesInit();
        WorldMutexInit();
        WorldLightInit();
        WmFadeInit();
        WorldTrackInit();
        WorldEncounterInit();
        WorldSetEncounters(1);
        WorldInitWaitSign();
        WmDialogsInit(g_WorldMessages);
        WorldZolomInit();
        WmInitOverlayTexturePrims();
        InitEffectPool();
        WorldActorsResetKawai();
        WorldPlayerEnterInit();
        WmSetMusicVolume(127);
        WmScriptInitVariables((WorldScripts*)g_WorldScript);
        WorldStartEvent(FUNCTION_START);
        WmScriptRunAll();
        g_WorldFlightCeiling = WmGetModelIdFromPcEntity() == MODEL_HIGHWIND ? HIGHWIND_CEILING : OVERWORLD_CEILING;
        if (*source == WORLD_EXIT_BATTLE || *source == WORLD_EXIT_TITLE || g_WorldState == WORLD_STATE_UNDERWATER ||
            g_WorldState == WORLD_STATE_SURFACE) {
            WorldRestoreVehicle();
            if (g_WorldState == WORLD_STATE_UNDERWATER || g_WorldState == WORLD_STATE_SURFACE) {
#ifdef RETAIL_JP
                WorldPlayerStepForward(2500);
#else
                WorldPlayerStepForward(3000);
#endif
            }
        }
        if (g_WorldMapId == WORLD_MAP_UNDERWATER) {
            WorldPlayerSetFlying(1);
            WmSetPcEntityY(SEA_LEVEL);
        }
        WorldLoadFirstBlocks();
        WmGetModelDataByModelId(WmGetPcCharModelIdFromParty());
        if (WmGetCurrentMusicTrack() < FIRST_LATE_TRACK) {
            WorldSetMusicForced(1);
        }
        if (WmGetCurrentMusicTrack() != 0) {
            WmPlayCurrentMusicTrack();
        } else {
            PlayMusicTrack(MUSIC_OVERWORLD);
        }
        WmHandleButtons();
        g_WorldState = FIRST_FRAME;
        while (g_WorldState < WORLD_STATE_UNDERWATER) {
            WmPrepareForRender();
            g_WorldTiltInput = 0;
            WmPrepareEntities();
            WmGetPosFromPcEntity(&position);
            difference = DISTANCE(position.vy, g_WorldCameraTargetHeight);
            if (g_WorldControlMode != CONTROL_CAMERA_FIXED) {
                if (WmIsPcEntityMoving() || difference > 200) {
                    target = (g_WorldCameraTargetHeight * 7 + position.vy) >> 3;
                } else if (difference > 50) {
                    target = position.vy <= g_WorldCameraTargetHeight ? g_WorldCameraTargetHeight - 50
                                                                      : g_WorldCameraTargetHeight + 50;
                } else {
                    target = position.vy;
                }
                value = target;
                g_WorldCameraTargetHeight = value;
            }
            WmHandleButtons();
            WorldCameraUpdateTransition();
            WmGetPosFromPcEntity(&position);
            WmUpdateLightingFromPoints(&position);
            WmScriptRunAll();
            WmCalcViewMatrix(g_WorldCameraAngle);
            WmUpdateStreamingAndPlayer(g_WorldCameraAngle, 1);
            WorldUpdateGroundEvent();
            WorldCameraUpdateTilt();
            WmUpdateWorldState();
            if (g_WorldState < WORLD_STATE_LEAVING) {
                WmDialogUpdate();
            }
            WorldBridgesUpdate();
            if ((g_WorldCameraView == VIEW_AIRSHIP && g_WorldBoarding == 0) ||
                (g_WorldMapId == WORLD_MAP_UNDERWATER && WorldPlayerIsReady())) {
                WmGetPosFromPcEntity(&position);
                height = WmGetPcEntityOriginalY();
                ground = height + 200;
                g_WorldCanRise = ground < position.vy;
                if (!g_WorldCanRise && !g_WorldBoarding) {
                    if (WmIsPcEntityModelInMask(MODEL_SUBMARINE_MASK)) {
                        WmSetPcEntityY(ground > SEA_LEVEL ? SEA_LEVEL : ground);
                    } else if (WmGetModelIdFromPcEntity() == MODEL_HIGHWIND || height < OVERWORLD_CEILING) {
                        WmSetPcEntityY(ground);
                    } else {
                        WorldPlayerStepBack();
                    }
                }
            }
            WmUpdateSkyboxOverlayVertexes(g_WorldCameraAngle);
            WorldHorizonDraw(g_WorldCameraAngle);
            WorldDrawWaitSign();
            WmFadeRender();
            if (g_WorldState < WORLD_STATE_LEAVING && g_WorldMapId != WORLD_MAP_SNOW) {
                WmUiMapUpdate(g_WorldCameraAngle);
            }
            WorldPlayerEnter(0);
            WorldTrackRun();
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
        WorldStartEvent(FUNCTION_END);
        while (WmScriptIsAnyScriptRuns()) {
            WmScriptRunAll();
        }
        WmAbortMapLoadingWrapper();
        WorldGetExit(source, entrance, battle);
        if (*source == WORLD_EXIT_BATTLE) {
            WmAddMutexPriority(LOADS_PARTY);
            WorldUpdateParty();
        }
        WorldStopSounds();
        while (DrawSync(1)) {
        }
        WorldStopDrawing();
    }
    return WmGetCurrRenderBufferId();
}
