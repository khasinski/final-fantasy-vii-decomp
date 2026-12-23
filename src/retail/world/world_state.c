//! PSYQ=3.3 CC1=2.6.3
#include "world_private.h"

extern s32 g_WorldCameraDistances[];
extern s32 g_WorldCameraHeights[];
extern s32 g_WorldCameraTransitionDistance;
extern s32 g_WorldDiveSpeed;

s32 WmFadeIsStopped(void);
s32 WmGetPcEntityWalkmeshRegion(void);
void CopyAreaName(s16 area);
void WmPrepareForRender(void);
void WmRemoveMutexPriority(s16 priority);
void WmSetFadeIn(s32 speed, s32 kind);
void WmSetPcEntityY(s32 y);
void WmSyncPartyAndPcModel(void);
void WmWriteSavemap(void);
void WorldPrimitivesInit(void);

void WorldUpdateParty(void) {
    if (g_PartyUpdatedByFieldScript == 1) {
        SysMenuLoadParty();
        SysMenuLoadPartyLimits();
        g_PartyUpdatedByFieldScript = 0;
    }
}

void WorldStopDrawing(void) {
    s32 left;

    do {
        left = BreakDraw();
        if (left == -1) {
            VSync(0);
        }
    } while (left == -1);
    if (left) {
        do {
        } while (IsIdleGPU(1));
    }
}

// Ends the movement of the camera at the start, opens the menu, dives and leaves the map
void WmUpdateWorldState(void) {
    VECTOR position;

    switch (g_WorldState) {
    case WORLD_STATE_STARTING:
        if (g_WorldCameraTransitionDistance != 0) {
            g_WorldCameraTransitionDistance += 80;
            if ((g_WorldCameraTransitionDistance >= (g_WorldCameraDistances[g_WorldCameraView] >> 1)) &&
                (g_WorldMapId != WORLD_MAP_UNDERWATER)) {
                g_WorldSkyVisible = 1;
            }
            if (g_WorldCameraTransitionDistance >= g_WorldCameraDistances[g_WorldCameraView]) {
                g_WorldCameraTransitionDistance = 0;
                if (g_WorldCameraTransition == 0) {
                    g_WorldState = WORLD_STATE_RUNNING;
                }
            }
        }
        if (g_WorldCameraTransition != 0) {
            g_WorldCameraTransition += 3;
            if (g_WorldCameraTransition >= g_WorldCameraHeights[g_WorldCameraView]) {
                g_WorldCameraTransition = 0;
                if (g_WorldMapId != WORLD_MAP_UNDERWATER) {
                    g_WorldSkyVisible = 1;
                }
                if (g_WorldCameraTransitionDistance == 0) {
                    g_WorldState = WORLD_STATE_RUNNING;
                }
            }
        }
        break;
    case WORLD_STATE_MENU:
        if (WmFadeIsStopped() != 0) {
            CopyAreaName(WmGetPcEntityWalkmeshRegion());
            WmWriteSavemap();
            WmAddMutexPriority(3);
            WorldUpdateParty();
            WorldStopDrawing();
            SysMenuShow(0);
            WmRemoveMutexPriority(3);
            WmFadeOut(1, 1);
            WmSyncPartyAndPcModel();
            WorldPrimitivesInit();
            WmPrepareForRender();
            WmSetFadeIn(16, 1);
            g_WorldState = WORLD_STATE_RUNNING;
        }
        break;
    case WORLD_STATE_SINKING:
    case WORLD_STATE_SURFACING:
        WmGetPosFromPcEntity(&position);
        WmSetPcEntityY(position.vy + g_WorldDiveSpeed);
        g_WorldDiveSpeed += g_WorldDiveSpeed >> 2;
        if (WmFadeIsStopped() != 0) {
            g_WorldState = g_WorldState == WORLD_STATE_SINKING ? WORLD_STATE_UNDERWATER : WORLD_STATE_SURFACE;
        }
        break;
    case WORLD_STATE_ENDING:
        g_WorldState = WORLD_STATE_LEAVING;
        break;
    default:
        if (g_WorldState < 0) {
            g_WorldState++;
            if (g_WorldState == 0) {
                SetDispMask(1);
                if (g_WorldMapId != WORLD_MAP_UNDERWATER) {
                    g_WorldSkyVisible = 1;
                }
                g_WorldState = WORLD_STATE_RUNNING;
                WmSetFadeIn(16, 1);
            }
        }
        break;
    }
}
