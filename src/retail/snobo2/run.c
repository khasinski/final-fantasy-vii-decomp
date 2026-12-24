//! PSYQ=3.6 CC1=2.6.3 COMM=true
#define SNOW_SECOND_COURSE
#include "../snobo/run.h"

extern SVECTOR g_SnowGroundVerts[3];
extern SVECTOR* g_SnowTileEdge;

extern SVECTOR g_SnowReplayRiderView;

void SnowRunFrameActive(void) {
    SnowSavePosition();
    if (g_SnowRunActive) {
        SnowMoveRider();
    }

    SNOW_PLACE_RIDER(g_SnowRiderView);

    SNOW_DRAW_COURSE(1, g_SnowCourse->tilesAhead[g_SnowSegment] + 1);
    if (g_SnowRunActive) {
        SnowUpdateCameraAngles();
    }

    g_SnowSavedSp = SetSp(SNOW_SCRATCH_STACK);
    SnowDrawRider(&g_SnowRiderView, SNOW_SCRATCH, g_SnowRunActive, 1);
    SetSp(g_SnowSavedSp);

    SnowDrawSky();
    SnowUpdateHud();
    if (g_SnowTimeTrial) {
        SnowRecordGhostFrame();
        SnowUpdateGhost();
    }
}

void SnowRunFrameReplay(void) {
    if (g_SnowRunActive) {
        SnowMoveRider();
    }

    SNOW_PLACE_RIDER(g_SnowReplayRiderView);

    SnowCalcReplayCamera(SNOW_SCRATCH);
    SNOW_DRAW_COURSE(1, g_SnowCourse->tilesAhead[g_SnowSegment] + 1);
    if (g_SnowRunActive) {
        SnowUpdateCameraAngles();
    }

    g_SnowSavedSp = SetSp(SNOW_SCRATCH_STACK);
    SnowDrawRider(&g_SnowReplayRiderView, SNOW_SCRATCH, g_SnowRunActive, 1);
    SetSp(g_SnowSavedSp);

    SnowDrawSky();
    SnowUpdateHud();
    if (g_SnowTimeTrial) {
        SnowUpdateGhost();
    }
}

// Moves the rider for one frame.
void SnowMoveRider(void) {
    SnowTile* tile;
    s32 i;
    s32 index;

    SnowCalcSurfaceNormal(g_SnowSegment, g_SnowPolyIdx, &g_SnowRider.normal, SNOW_SCRATCH);
    SnowUpdateRiderPhysics(&g_SnowRider, SNOW_SCRATCH);
    SnowFollowTrack(&g_SnowRider.position, &g_SnowSavedPosition);
    g_SnowCurSec = g_SnowSegment + g_SnowCourseFirstSec[g_SnowCourseId];
    tile = &g_SnowTiles[g_SnowCourse->tiles[g_SnowSegment]];
    SnowLoadSegmentOrigin();
    SnowUpdateCamera(0);

    // The three corners of the triangle below the rider.
    g_SnowTileEdge = SnowPreviousRow(tile);
    for (i = 0; i < 3; i++) {
        index = tile->polys.bytes[g_SnowPolyIdx][i];
        g_SnowGroundVerts[i] = tile->verts[index];
        if (index < SNOW_ROW) {
            g_SnowGroundVerts[i].vy = g_SnowTileEdge[index].vy - g_SnowTileEdge->vy;
        }
    }
    g_SnowRider.ground =
        (SnowPlaneHeight(&g_SnowLocal, &g_SnowGroundVerts[0], &g_SnowGroundVerts[1], &g_SnowGroundVerts[2]) +
         g_SnowCourse->points[g_SnowSegment].y)
        << 12;
    SnowUpdateJump(&g_SnowRider);
    SnowUpdateTargetTilt(g_SnowRider.airborneTicks);
}
