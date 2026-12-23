//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "tile.h"
#include "yaw.h"

typedef struct {
    /* 0x00 */ u8 pad00[0x10];
    /* 0x10 */ SVECTOR target;
    /* 0x18 */ u8 pad18[8];
    /* 0x20 */ VECTOR position;
    /* 0x30 */ u8 pad30[0x10];
    /* 0x40 */ MATRIX mat;
} SnowCamWork;

extern s16 g_SnowSegYaw;
extern s16 g_SnowPolyIdx;
extern s16 g_SnowCourseId;
extern s16 g_SnowCourseGoalSec[];
extern u8 g_SnowSectionTiles[];
extern s16 g_SnowGoalVerts[];
extern SnowPoint g_SnowSectionOrigins[];
extern SnowPoint g_SnowCamPos;

// Puts the camera on the goal line, across the course from the rider.
void SnowPlaceGoalCamera(SnowCamWork* work) {
    s16 section = g_SnowCourseGoalSec[g_SnowCourseId];
    s16 column;
    SnowTile* tile;
    SVECTOR* vert;
    s32 yaw = g_SnowSegYaw;
    SnowPoint* origin;

    SnowYawMatrixAt(&g_SnowSinCos[yaw & 0xFFF], &work->mat);
    column = g_SnowPolyIdx >> 1;
    column %= 6;
    column = g_SnowGoalVerts[column];
    tile = &g_SnowTiles[g_SnowSectionTiles[section]];
    vert = &tile->verts[column];
    work->target.vx = vert->vx;
    work->target.vy = vert->vy;
    work->target.vz = vert->vz - 0x80;
    ApplyMatrix(&work->mat, &work->target, &work->position);
    origin = &g_SnowSectionOrigins[section];
    g_SnowCamPos.x = work->position.vx + origin->x;
    g_SnowCamPos.y = work->position.vy + origin->y;
    g_SnowCamPos.z = work->position.vz + origin->z;
}
