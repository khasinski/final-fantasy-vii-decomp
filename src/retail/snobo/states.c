//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "region.h"
#include "tile.h"
#include <libgpu.h>

#define SNOW_SCRATCH ((void*)0x1F800000)
#define SNOW_PAD_START 0x800
#define SNOW_PAD_L1 4
#define SNOW_PAD_CROSS 0x40
#define SNOW_SEGMENT_GOAL 0x80
#define SNOW_STATE_START 0x10
#define SNOW_INTRO_FRAMES 256

typedef struct {
    /* 0x00 */ s32 timer;
    /* 0x04 */ s32 level;
} SnowFade;

typedef struct {
    s16 values[8];
} SnowCamPreset;

typedef struct {
    /* 0x00 */ s16 id;
    /* 0x04 */ s32 args[5];
} SnowAkaoCommand;

extern SnowFade g_SnowFade;
#ifdef SNOW_PAL
extern u8 g_SnowFinishDone;
#endif
extern u_long* g_SnowOt;
extern u8 g_SnowRunning; // cleared to leave the minigame
extern u8 g_SnowTimerRunning;
extern u8 g_SnowGoalReady;
extern s16 g_SnowGoalTimer;
extern u32 g_SnowPadA; // pressed since the last frame
extern u32 g_SnowPadB; // held
extern s16 g_SnowDoubleVSync; // paused
extern s16 g_SnowHudActive;
extern s16 g_SnowPaused; // frames up to the next cloud of snow
extern s16 g_SnowCameraMode;
extern s16 g_SnowPolyIdx;
extern s16 g_SnowCurSec;
extern s16 g_SnowCourseId;
extern s16 g_SnowCourseFirstSec[];
extern s16 g_SnowCourseGoalSec[];
extern VECTOR g_SnowSavedPosition;
extern SVECTOR g_SnowLocal; // the rider on the current tile
extern SVECTOR g_SnowIntroView;
extern SVECTOR g_SnowRiderView;
extern SnowPoint g_SnowCamPos;
extern MATRIX g_SnowCamMat;
extern SnowCamPreset g_SnowCamPreset;
extern SnowCamPreset g_SnowDefaultCamPreset;
extern SnowAkaoCommand g_AkaoCmd;
extern u32 g_SnowSavedSp;
extern void (*g_SnowMainFunc)(void);

void SnowDrawColorFade(u32 color, u_long* ot);
void SnowDrawFade(s32 level, u_long* ot);
void SnowSavePosition(void);
void SnowCalcSurfaceNormal(s32 segment, s32 poly, SVECTOR* normal, void* work);
void SnowMoveRider(SnowRider* rider, void* work);
void SnowFollowTrack(VECTOR* position, VECTOR* previous);
void SnowLoadSegmentOrigin(void);
void SnowCalcCameraFixed(void* work);
void SnowUpdateCamera(s32 mode);
void SnowPlaceGoalCamera(void* work);
s32 SnowPlaneHeight(SVECTOR* p, SVECTOR* v0, SVECTOR* v1, SVECTOR* v2);
void SnowUpdateJump(SnowRider* rider);
void SnowNormalToAngles(SVECTOR* normal, SVECTOR* angles);
void SnowDrawCourse(u8 flat, s32 behind, s16 count);
void SnowUpdateCameraAngles(void);
u32 SetSp(u32 sp);
void SnowDrawRider(SVECTOR* position, void* work, s32 shadow, s32 ghost);
void SnowSpawnSpray(SnowRider* rider);
void SnowDrawWake(SnowRider* rider, MATRIX* camera, void* work, s32 moving);
void SnowDrawSky(void);
void SnowUpdateHud(void);
void SnowCheckGoal(void);
void SnowUpdateReverbMode(void);
void SnowStepRun(s32 move, s32 draw);
void AkaoExec(void);

void SnowMainNext(void);
void SnowMainRun(void);
void SnowUpdateGoalCheck(void);
void SnowUpdateFinishState(void);
void SnowEndResult(void);

void SnowUpdateIntroFade(void) {
    u8 c;

    g_SnowFade.timer += 4;
    c = g_SnowFade.timer;
    SnowDrawColorFade((c << 16) | (c << 8) | c, g_SnowOt);
    if (g_SnowFade.timer >= 0xFC) {
        g_SnowFade.timer = 0;
        g_SnowMainFunc = SnowMainNext;
    }
}

// Moves the camera around the waiting rider until the run starts.
void SnowMainNext(void) {
    s32 time;

    time = ++g_SnowFade.timer;
    if (time < 128) {
        SnowDrawFade(0x100 - time * 2, g_SnowOt);
    }
    if (time < SNOW_INTRO_FRAMES) {
        g_SnowCamPreset.values[0] = ((time * 0x60) >> 8) - 0x20;
        g_SnowCamPreset.values[1] = 0x1000 - ((time * 0x800) >> 8);
        g_SnowCamPreset.values[2] = 0;
        g_SnowCamPreset.values[4] = 0;
        g_SnowCamPreset.values[5] = ((time * 0x40) >> 8) + 0x40;
        g_SnowCamPreset.values[6] = ((time * 0xE0) >> 8) + 0x60;
    } else {
        g_SnowCamPreset = g_SnowDefaultCamPreset;
    }
    SnowFollowTrack(&g_SnowRider.position, &g_SnowRider.position);
    SnowLoadSegmentOrigin();
    SnowCalcCameraFixed(SNOW_SCRATCH);
    SnowDrawCourse(0, 1, 2);
    g_SnowIntroView.vx = (g_SnowRider.position.vx >> 12) - g_SnowCamPos.x;
    g_SnowIntroView.vy = (g_SnowRider.position.vy >> 12) - g_SnowCamPos.y;
    g_SnowIntroView.vz = (g_SnowRider.position.vz >> 12) - g_SnowCamPos.z;
    SnowDrawRider(&g_SnowIntroView, SNOW_SCRATCH, 1, 1);
    SnowDrawSky();
    SnowUpdateHud();
    if (g_SnowRider.state.bytes[0] != SNOW_STATE_START && g_SnowFade.timer > SNOW_INTRO_FRAMES) {
        g_SnowTimerRunning = 1;
        g_SnowMainFunc = SnowMainRun;
    }
}

void SnowMainRun(void) {
    SVECTOR verts[5]; // only three of them are used
    SnowTile* tile;
    SVECTOR* edge;
    s32 i;
    s32 index;

    SnowSavePosition();
    if ((g_SnowPadA & SNOW_PAD_START) && !(g_SnowPadB & SNOW_PAD_L1)) {
        g_SnowDoubleVSync ^= 1;
        if (g_SnowDoubleVSync) {
            g_AkaoCmd.id = 0x99;
        } else {
            g_AkaoCmd.id = 0x98;
        }
        AkaoExec();
    }
    g_SnowHudActive = !g_SnowDoubleVSync;
    if (g_SnowHudActive) {
        SnowCalcSurfaceNormal(g_SnowSegment, g_SnowPolyIdx, &g_SnowRider.normal, SNOW_SCRATCH);
        SnowMoveRider(&g_SnowRider, SNOW_SCRATCH);
        SnowFollowTrack(&g_SnowRider.position, &g_SnowSavedPosition);
        g_SnowCurSec = g_SnowSegment + g_SnowCourseFirstSec[g_SnowCourseId];
        tile = &g_SnowTiles[g_SnowCourse->tiles[g_SnowSegment]];
        SnowLoadSegmentOrigin();
        SnowUpdateCamera(g_SnowCameraMode);

        // The first row of a tile takes its heights from the last row of the tile before.
        edge = tile->verts;
        if (g_SnowSegment > 0) {
            edge = &g_SnowTiles[g_SnowCourse->tiles[g_SnowSegment - 1]].verts[SNOW_TILE_VERTS - SNOW_ROW];
        }
        for (i = 0; i < 3; i++) {
            index = tile->polys[g_SnowPolyIdx][i];
            verts[i] = tile->verts[index];
            if (index < SNOW_ROW) {
                verts[i].vy = edge[index].vy - edge->vy;
            }
        }
        g_SnowRider.ground = (SnowPlaneHeight(&g_SnowLocal, &verts[0], &verts[1], &verts[2]) +
                              g_SnowCourse->points[g_SnowSegment].y)
                             << 12;
        SnowUpdateJump(&g_SnowRider);
        if (g_SnowRider.airborneTicks > 8) {
            g_SnowRider.targetTilt.vz = 0;
            g_SnowRider.targetTilt.vx = 0;
        } else {
            SnowNormalToAngles(&g_SnowRider.normal, &g_SnowRider.targetTilt);
        }
    }
    g_SnowRiderView.vx = (g_SnowRider.position.vx >> 12) - g_SnowCamPos.x;
    g_SnowRiderView.vy = (g_SnowRider.position.vy >> 12) - g_SnowCamPos.y;
    g_SnowRiderView.vz = (g_SnowRider.position.vz >> 12) - g_SnowCamPos.z;
    SnowDrawCourse(0, 1, g_SnowCourse->sections[g_SnowSegment] + 1);
    if (g_SnowHudActive) {
        SnowUpdateCameraAngles();
    }
    g_SnowSavedSp = SetSp(0x1F8003FC);
    SnowDrawRider(&g_SnowRiderView, SNOW_SCRATCH, g_SnowHudActive, 1);
    SetSp(g_SnowSavedSp);
    if (g_SnowHudActive) {
        if (g_SnowPaused-- < 0 && g_SnowRider.airborneTicks < 4) {
            SnowSpawnSpray(&g_SnowRider);
            g_SnowPaused = 8;
        }
        SnowDrawWake(&g_SnowRider, &g_SnowCamMat, SNOW_SCRATCH, g_SnowHudActive);
    }
    SnowDrawSky();
    SnowUpdateHud();
    SnowCheckGoal();
    SnowUpdateReverbMode();
    if (g_SnowCourse->flags[g_SnowSegment] & SNOW_SEGMENT_GOAL) {
        SnowPlaceGoalCamera(SNOW_SCRATCH);
        g_SnowMainFunc = SnowUpdateGoalCheck;
    }
}

// The camera stays at the goal while the rider goes through it.
void SnowUpdateGoalCheck(void) {
    g_SnowPadA = 0;
    g_SnowPadB = 0;
    SnowStepRun(1, 1);
    if (g_SnowCurSec == g_SnowCourseGoalSec[g_SnowCourseId]) {
        if (g_SnowGoalTimer >= 60) {
            switch (g_SnowRider.state.bytes[0]) {
            case 1:
            case 0x11:
            case 0x12:
                g_SnowRider.state.value = 3;
                break;
            }
        }
        if (g_SnowGoalReady != 0) {
            g_SnowFade.level = 0;
            g_SnowFade.timer = 0;
#ifdef SNOW_PAL
            g_SnowFinishDone = 0;
#endif
            g_SnowMainFunc = SnowUpdateFinishState;
        }
    }
}

void SnowUpdateFinishState(void) {
    g_SnowRider.velocity -= 0xC00;
    if (g_SnowRider.state.bytes[0] >= 3 && g_SnowRider.state.bytes[0] <= 6) {
        g_SnowPadA = 0;
        g_SnowPadB |= SNOW_PAD_CROSS;
    } else {
        g_SnowPadA = 0;
        g_SnowPadB = 0;
    }
    SnowStepRun(1, 1);
    if (++g_SnowFade.timer > 60) {
        g_SnowFade.level += 2;
        SnowDrawFade(g_SnowFade.level, g_SnowOt);
        if (g_SnowFade.level >= 0xFC) {
            g_SnowMainFunc = SnowEndResult;
        }
    }
}

void SnowEndResult(void) {
    s32 level = g_SnowFade.level -= 4;

    level &= 0xFF;
    SnowDrawColorFade((level << 16) | (level << 8) | level, g_SnowOt);
    if (g_SnowFade.level <= 0) {
        g_SnowRunning = 0;
    }
}
