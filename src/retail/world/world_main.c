//! PSYQ=3.3 CC1=2.6.3
#include "world_private.h"

#define SOFT_RESET_BUTTONS (PAD_START | PAD_SELECT | PAD_R1 | PAD_R2 | PAD_L1 | PAD_L2)
#define FIRST_FRAME (-15) // the script and the camera settle before the player gets control

#ifdef RETAIL_JP
#define STORY_STAGE() WorldGetStoryStage()
#define IS_LATE_STAGE() (((u32)(WorldGetStoryStage() - 1) >> 1) & 1)
#else
#define STORY_STAGE() stage
#define IS_LATE_STAGE() (stage == 3 || stage == 4 || stage == 6 || stage == 8)
#endif

#define OVERWORLD_CEILING 2000
#define HIGHWIND_CEILING 4000
#define SEA_LEVEL (-3000)
#define SINK_LIMIT 200

enum { WORLD_FROM_FIELD, WORLD_FROM_BATTLE, WORLD_FROM_MENU };
enum { WORLD_EXIT_FIELD = 1 };
enum { WORLD_LEAVING = 9 };
enum { MODEL_SUBMARINE_MASK = 0x2000 };
enum { LAST_WORLD_WITH_RUNNING_MUSIC = 6 };

extern s32 g_WorldScreenDistance;
extern FieldScriptHeader g_WorldMessages[];
extern u32 g_WorldScript[];

s32 WorldGetSavedMap(void);
s32 WorldGetStoryStage(void);
void WmLoadTxzDataAndInit(s32 file);
void WorldStopSounds(void);
void WorldUseLateMap(s32 late);
void WmUiMapCreate(void);
void InitWorldState(void);
void WmReadSavemap(s32* source, s32* entrance, s32 isNotSnow);
void UpdateFogRanges(void);
void WorldPrimitivesInit(void);
void WorldMutexInit(void);
void WorldLightInit(void);
void WmFadeInit(void);
void WorldTrackInit(void);
void WorldEncounterInit(void);
void InitSpritePrims(void);
void WmDialogsInit(FieldScriptHeader* messages);
void WorldZolomInit(void);
void WmInitOverlayTexturePrims(void);
void InitEffectPool(void);
void WorldActorsResetKawai(void);
void WorldPlayerEnterInit(void);
void WmScriptInitVariables(u32* script);
void WmScriptRunAll(void);
void WorldPlayerRestoreVehicle(void);
void WorldReloadChunksAt(s32 distance);
void WmSetPcEntityY(s32 y);
void WorldLoadAllChunks(void);
s32 WmGetCurrentMusicTrack(void);
void WmPlayCurrentMusicTrack(void);
void WmHandleButtons(void);
void WmPrepareForRender(void);
void WmPrepareEntities(void);
void WorldCameraTurn(void);
void WmUpdateLightingFromPoints(VECTOR* position);
void WmCalcViewMatrix(s16 angle);
void WmUpdateStreamingAndCamera(s16 angle, s32 load);
void UpdateSurfaceEffect(void);
void WorldCheckExit(void);
void WmUpdateWorldState(void);
void WmDialogUpdate(void);
void WmUpdateAmbientSoundTimers(void);
s32 WmGetPcEntityOriginalY(void);
void WorldPlayerStepBack(void);
void WmUpdateSkyboxOverlayVertexes(s16 angle);
void WorldDrawPanorama(s16 angle);
void UpdateFadeOverlay(void);
void WmFadeRender(void);
void WmUiMapUpdate(s16 angle);
void UpdateWorldMode(void);
void WorldDrawActors(void);
void WmUpdateEffects(void);
void WmUpdateZolom(void);
void WorldUpdateLoading(void);
void WorldUpdateEncounter(void);
void WmRenderAll(s16 skipped);
void WmResetGame(void);
s32 WmScriptIsAnyScriptRuns(void);
void WmAbortMapLoadingWrapper(void);
void GetSavedParams(s32* exit, s32* target, s32* flags);
void WorldUpdateParty(void);
void WorldStopDrawing(void);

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
    while (g_WorldState < WORLD_LEAVING) {
        if (*source != WORLD_FROM_FIELD) {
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
        stage = WorldGetStoryStage();
#endif
        if (*source == WORLD_FROM_FIELD && (u32)(*entrance - 36) < 4) {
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
        if (*source == WORLD_FROM_BATTLE || *source == WORLD_FROM_MENU || g_WorldState == 6 || g_WorldState == 7) {
            WorldPlayerRestoreVehicle();
            if (g_WorldState == 6 || g_WorldState == 7) {
#ifdef RETAIL_JP
                WorldReloadChunksAt(2500);
#else
                WorldReloadChunksAt(3000);
#endif
            }
        }
        if (g_WorldMapId == WORLD_MAP_UNDERWATER) {
            WorldPlayerSetHidden(1);
            WmSetPcEntityY(SEA_LEVEL);
        }
        WorldLoadAllChunks();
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
            WorldCheckExit();
            WmUpdateWorldState();
            if (g_WorldState < WORLD_LEAVING) {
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
            WorldDrawPanorama(g_WorldCameraAngle);
            UpdateFadeOverlay();
            WmFadeRender();
            if (g_WorldState < WORLD_LEAVING && g_WorldMapId != WORLD_MAP_SNOW) {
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
        GetSavedParams(source, entrance, flags);
        if (*source == WORLD_EXIT_FIELD) {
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
