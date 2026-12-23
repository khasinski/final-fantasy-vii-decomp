//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include <game.h>
#include <akao.h>
#include "region.h"
#include "run.h"
#include <libgpu.h>

#define SNOW_INTRO_FRAMES 256

extern s16 g_SnowCameraMode;
extern SVECTOR g_SnowTitleView;
extern SVECTOR g_SnowRunView;

void SnowCheckGoal(void);
void SnowStepRun(s32 move, s32 draw);

void SnowMainTitle(void);
void SnowMainRun(void);
void SnowMainGoal(void);
void SnowMainFinish(void);
void SnowMainFadeOut(void);

void SnowMainFadeIn(void) {
    u8 c;

    g_SnowFade.timer += 4;
    c = g_SnowFade.timer;
    SnowDrawColorFade((c << 16) | (c << 8) | c, g_SnowOt);
    if (g_SnowFade.timer >= 0xFC) {
        g_SnowFade.timer = 0;
        g_SnowMainState = SnowMainTitle;
    }
}

// Moves the camera around the waiting rider until the run starts.
void SnowMainTitle(void) {
    s32 time;

    time = ++g_SnowFade.timer;
    if (time < 128) {
        SnowDrawFade(0x100 - time * 2, g_SnowOt);
    }
    if (time < SNOW_INTRO_FRAMES) {
        g_SnowCamPreset.rot.vx = ((time * 0x60) >> 8) - 0x20;
        g_SnowCamPreset.rot.vy = 0x1000 - ((time * 0x800) >> 8);
        g_SnowCamPreset.rot.vz = 0;
        g_SnowCamPreset.offset.vx = 0;
        g_SnowCamPreset.offset.vy = ((time * 0x40) >> 8) + 0x40;
        g_SnowCamPreset.offset.vz = ((time * 0xE0) >> 8) + 0x60;
    } else {
        g_SnowCamPreset = g_SnowDefaultCamPreset;
    }
    SnowFollowTrack(&g_SnowRider.position, &g_SnowRider.position);
    SnowLoadSegmentOrigin();
    SnowCalcCameraFixed(SNOW_SCRATCH);
    SnowDrawCourse(0, 1, 2);
    g_SnowTitleView.vx = (g_SnowRider.position.vx >> 12) - g_SnowCamPos.x;
    g_SnowTitleView.vy = (g_SnowRider.position.vy >> 12) - g_SnowCamPos.y;
    g_SnowTitleView.vz = (g_SnowRider.position.vz >> 12) - g_SnowCamPos.z;
    SnowDrawRider(&g_SnowTitleView, SNOW_SCRATCH, 1, 1);
    SnowDrawSky();
    SnowUpdateHud();
    if (g_SnowRider.state.bytes[0] != SNOW_STATE_READY && g_SnowFade.timer > SNOW_INTRO_FRAMES) {
        g_SnowTimerRunning = 1;
        g_SnowMainState = SnowMainRun;
    }
}

void SnowMainRun(void) {
    SVECTOR verts[5]; // only three of them are used
    SnowTile* tile;
    SVECTOR* edge;
    s32 i;
    s32 index;

    SnowSavePosition();
    if ((g_SnowPressedButtons & SNOW_PAD_START) && !(g_SnowButtons & SNOW_PAD_L1)) {
        g_SnowPaused ^= 1;
        if (g_SnowPaused) {
            g_AkaoCmd.opcode = AKAO_APPLY_ALL_PENDING_UPDATES;
        } else {
            g_AkaoCmd.opcode = AKAO_FLUSH_ALL_PENDING_UPDATES;
        }
        AkaoExec();
    }
    g_SnowRunActive = !g_SnowPaused;
    if (g_SnowRunActive) {
        SnowCalcSurfaceNormal(g_SnowSegment, g_SnowPolyIdx, &g_SnowRider.normal, SNOW_SCRATCH);
        SnowUpdateRiderPhysics(&g_SnowRider, SNOW_SCRATCH);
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
    g_SnowRunView.vx = (g_SnowRider.position.vx >> 12) - g_SnowCamPos.x;
    g_SnowRunView.vy = (g_SnowRider.position.vy >> 12) - g_SnowCamPos.y;
    g_SnowRunView.vz = (g_SnowRider.position.vz >> 12) - g_SnowCamPos.z;
    SnowDrawCourse(0, 1, g_SnowCourse->sections[g_SnowSegment] + 1);
    if (g_SnowRunActive) {
        SnowUpdateCameraAngles();
    }
    g_SnowSavedSp = SetSp(0x1F8003FC);
    SnowDrawRider(&g_SnowRunView, SNOW_SCRATCH, g_SnowRunActive, 1);
    SetSp(g_SnowSavedSp);
    if (g_SnowRunActive) {
        if (g_SnowCloudTimer-- < 0 && g_SnowRider.airborneTicks < 4) {
            SnowSpawnSpray(&g_SnowRider);
            g_SnowCloudTimer = 8;
        }
        SnowDrawWake(&g_SnowRider, &g_SnowCamMat, SNOW_SCRATCH, g_SnowRunActive);
    }
    SnowDrawSky();
    SnowUpdateHud();
    SnowCheckGoal();
    SnowUpdateMusicVolume();
    if (g_SnowCourse->flags[g_SnowSegment] & SNOW_SEGMENT_GOAL) {
        SnowPlaceGoalCamera(SNOW_SCRATCH);
        g_SnowMainState = SnowMainGoal;
    }
}

// The camera stays at the goal while the rider goes through it.
void SnowMainGoal(void) {
    g_SnowPressedButtons = 0;
    g_SnowButtons = 0;
    SnowStepRun(1, 1);
    if (g_SnowCurSec == g_SnowCourseGoalSec[g_SnowCourseId]) {
        if (g_SnowPolyIdx >= 60) {
            switch (g_SnowRider.state.bytes[0]) {
            case SNOW_STATE_IDLE:
            case SNOW_STATE_TURN_LEFT:
            case SNOW_STATE_TURN_RIGHT:
                g_SnowRider.state.value = SNOW_STATE_JUMP;
                break;
            }
        }
        if (g_SnowGoalReady != 0) {
            g_SnowFade.level = 0;
            g_SnowFade.timer = 0;
#ifdef SNOW_PAL
            g_SnowTimerRunning = 0;
#endif
            g_SnowMainState = SnowMainFinish;
        }
    }
}

void SnowMainFinish(void) {
    g_SnowRider.velocity -= 0xC00;
    if (g_SnowRider.state.bytes[0] >= SNOW_STATE_JUMP && g_SnowRider.state.bytes[0] <= SNOW_STATE_TRICK) {
        g_SnowPressedButtons = 0;
        g_SnowButtons |= SNOW_PAD_CROSS;
    } else {
        g_SnowPressedButtons = 0;
        g_SnowButtons = 0;
    }
    SnowStepRun(1, 1);
    if (++g_SnowFade.timer > 60) {
        g_SnowFade.level += 2;
        SnowDrawFade(g_SnowFade.level, g_SnowOt);
        if (g_SnowFade.level >= 0xFC) {
            g_SnowMainState = SnowMainFadeOut;
        }
    }
}

void SnowMainFadeOut(void) {
    s32 level = g_SnowFade.level -= 4;

    level &= 0xFF;
    SnowDrawColorFade((level << 16) | (level << 8) | level, g_SnowOt);
    if (g_SnowFade.level <= 0) {
        g_SnowRunning = 0;
    }
}
