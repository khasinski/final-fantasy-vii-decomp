//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "tile.h"

#define SNOW_SCRATCH ((void*)0x1F800000)

extern u8 g_SnowGoalReady;
extern s16 g_SnowHudActive;
extern s16 g_SnowPolyIdx;
extern s16 g_SnowCurSec;
extern s16 g_SnowCourseId;
extern s16 g_SnowCourseFirstSec[];
extern s16 g_SnowCourseGoalSec[];
extern VECTOR g_SnowSavedPosition;
extern SVECTOR g_SnowLocal; // the rider on the current tile
extern SVECTOR g_SnowRiderView;
extern SnowPoint g_SnowCamPos;
extern u32 g_SnowSavedSp;

void SnowSavePosition(void);
void SnowCalcSurfaceNormal(s32 segment, s32 poly, SVECTOR* normal, void* work);
void SnowMoveRider(SnowRider* rider, void* work);
void SnowFollowTrack(VECTOR* position, VECTOR* previous);
void SnowUpdateCamLookAt(void* work);
s32 SnowPlaneHeight(SVECTOR* p, SVECTOR* v0, SVECTOR* v1, SVECTOR* v2);
void SnowUpdateJump(SnowRider* rider);
void SnowNormalToAngles(SVECTOR* normal, SVECTOR* angles);
void SnowDrawCourse(u8 flat, s32 behind, s16 count);
void SnowUpdateCameraAngles(void);
u32 SetSp(u32 sp);
void SnowDrawRider(SVECTOR* position, void* work, s32 shadow, s32 ghost);
void SnowUpdateHud(void);
void SnowUpdateReverbMode(void);

// One frame of a run. The first argument moves the rider, the second one draws the course.
void SnowStepRun(s32 move, s32 draw) {
    SVECTOR verts[3];
    SnowTile* tile;
    SVECTOR* edge;
    s32 i;
    s32 index;

    SnowSavePosition();
    g_SnowHudActive = 1;
    if (move) {
        SnowCalcSurfaceNormal(g_SnowSegment, g_SnowPolyIdx, &g_SnowRider.normal, SNOW_SCRATCH);
        SnowMoveRider(&g_SnowRider, SNOW_SCRATCH);
    }
    if (!g_SnowGoalReady) {
        SnowFollowTrack(&g_SnowRider.position, &g_SnowSavedPosition);
        g_SnowCurSec = g_SnowSegment + g_SnowCourseFirstSec[g_SnowCourseId];
    }
    tile = &g_SnowTiles[g_SnowCourse->tiles[g_SnowSegment]];
    SnowUpdateCamLookAt(SNOW_SCRATCH);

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
    if (!g_SnowGoalReady) {
        g_SnowRider.ground = (SnowPlaneHeight(&g_SnowLocal, &verts[0], &verts[1], &verts[2]) +
                              g_SnowCourse->points[g_SnowSegment].y)
                             << 12;
    } else {
        g_SnowRider.ground = 0x7FFFFFFF;
    }
    if (move) {
        SnowUpdateJump(&g_SnowRider);
    }
    if (g_SnowRider.airborneTicks > 8) {
        g_SnowRider.targetTilt.vz = 0;
        g_SnowRider.targetTilt.vx = 0;
    } else {
        SnowNormalToAngles(&g_SnowRider.normal, &g_SnowRider.targetTilt);
    }
    g_SnowRiderView.vx = (g_SnowRider.position.vx >> 12) - g_SnowCamPos.x;
    g_SnowRiderView.vy = (g_SnowRider.position.vy >> 12) - g_SnowCamPos.y;
    g_SnowRiderView.vz = (g_SnowRider.position.vz >> 12) - g_SnowCamPos.z;
    if (draw) {
        SnowDrawCourse(0, 7 - (g_SnowCourseGoalSec[g_SnowCourseId] - g_SnowCurSec), 8);
    }
    SnowUpdateCameraAngles();
    g_SnowSavedSp = SetSp(0x1F8003FC);
    SnowDrawRider(&g_SnowRiderView, SNOW_SCRATCH, g_SnowHudActive, 0);
    SetSp(g_SnowSavedSp);
    SnowUpdateHud();
    SnowUpdateReverbMode();
}

extern u8 g_SnowCourseLocations[];
extern u8 g_SnowSavedLocation; // in the save map, at 0xD72

void SnowSaveCourseLocation(void) {
    g_SnowSavedLocation = g_SnowCourseLocations[g_SnowCourseId];
}
