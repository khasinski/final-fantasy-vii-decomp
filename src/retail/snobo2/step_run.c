//! PSYQ=3.6 CC1=2.6.3 COMM=true
#define SNOW_SECOND_COURSE
#include "../snobo/tile.h"

#define SNOW_SCRATCH ((void*)0x1F800000)

extern s16 g_SnowPolyIdx;
extern s16 g_SnowCurSec;
extern s16 g_SnowCourseId;
extern s16 g_SnowCourseFirstSec[];
extern VECTOR g_SnowSavedPosition;
extern SVECTOR g_SnowLocal; // the rider on the current tile
extern SVECTOR g_SnowGroundVerts[3];
extern SVECTOR* g_SnowTileEdge;

void SnowCalcSurfaceNormal(s32 segment, s32 poly, SVECTOR* normal, void* work);
void SnowUpdateRiderPhysics(SnowRider* rider, void* work);
void SnowFollowTrack(VECTOR* position, VECTOR* previous);
void SnowLoadSegmentOrigin(void);
void SnowUpdateCamera(s32 mode);
s32 SnowPlaneHeight(SVECTOR* p, SVECTOR* v0, SVECTOR* v1, SVECTOR* v2);
void SnowUpdateJump(SnowRider* rider);
void SnowNormalToAngles(SVECTOR* normal, SVECTOR* angles);

// Moves the rider for one frame.
void Snow2UpdateCamera(void) {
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

    // The first row of a tile takes its heights from the last row of the tile before.
    if (g_SnowSegment > 0) {
        g_SnowTileEdge = &g_SnowTiles[g_SnowCourse->tiles[g_SnowSegment - 1]].verts[SNOW_TILE_VERTS - SNOW_ROW];
    } else {
        g_SnowTileEdge = tile->verts;
    }
    for (i = 0; i < 3; i++) {
        index = tile->polys[g_SnowPolyIdx][i];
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
    if (g_SnowRider.airborneTicks > 8) {
        g_SnowRider.targetTilt.vz = 0;
        g_SnowRider.targetTilt.vx = 0;
    } else {
        SnowNormalToAngles(&g_SnowRider.normal, &g_SnowRider.targetTilt);
    }
}
