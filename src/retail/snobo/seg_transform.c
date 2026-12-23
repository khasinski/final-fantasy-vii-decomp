//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include "snow.h"

typedef struct {
    /* 0x00 */ u8 pad00[0x08];
    /* 0x08 */ u8* tileTypes;
    /* 0x0C */ u8* flags;
    /* 0x10 */ u8 pad10[0x08];
    /* 0x18 */ s16* headings;
    /* 0x1C */ SnowPoint* points;
} SnowTrackCourse;

typedef struct {
    /* 0x000 */ s16 kind;
    /* 0x002 */ s16 pad002[3];
    /* 0x008 */ SVECTOR verts[72];
    /* 0x248 */ s32 pad248;
    /* 0x24C */ u8 polys[74][4];
} SnowTrackTile;

typedef struct {
    /* 0x00 */ u8 pad00[0x10];
    /* 0x10 */ SnowTrackCourse* course;
    /* 0x14 */ MATRIX mat;
    /* 0x34 */ SVECTOR local;
    /* 0x3C */ SnowTrackTile* tile;
    /* 0x40 */ VECTOR worldPos;
} SnowTrackWork;

typedef struct {
    u16 sin;
    u16 cos;
} SnowSinCos;

extern SnowTrackTile g_SnowTrackTiles[];
extern SnowSinCos g_SnowSinCos[4096];

void SnowTransformToSegment(SnowTrackWork* work, s16 segment) {
    u8 type;
    s32 angle;
    s32 sinVal;
    s32 cosVal;
    SnowSinCos* sc;
    SnowPoint* point;

    type = work->course->tileTypes[segment];
    work->tile = &g_SnowTrackTiles[type];

    angle = -work->course->headings[segment];
    sc = &g_SnowSinCos[angle & 0xfff];
    sinVal = sc->sin;
    cosVal = sc->cos;

    work->mat.m[1][1] = 0x1000;
    work->mat.m[0][1] = 0;
    work->mat.m[1][0] = 0;
    work->mat.m[1][2] = 0;
    work->mat.m[2][1] = 0;
    work->mat.m[0][2] = sinVal;
    sinVal = -sinVal;
    work->mat.m[0][0] = cosVal;
    work->mat.m[2][0] = sinVal;
    work->mat.m[2][2] = cosVal;

    point = &work->course->points[segment];
    work->local.vx = work->worldPos.vx - point->x;
    work->local.vz = work->worldPos.vz - point->z;
    ApplyMatrixSV(&work->mat, &work->local, &work->local);
}
