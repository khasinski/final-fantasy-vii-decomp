//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include "snow.h"

typedef struct {
    /* 0x00 */ u8 pad00[0x04];
    /* 0x04 */ s16 curve;
    /* 0x06 */ u8 pad06[0x32];
    /* 0x38 */ s16 width;
} SnowCurveSegment;

typedef struct {
    /* 0x00 */ u8 pad00[0x08];
    /* 0x08 */ u8* tileTypes;
    /* 0x0C */ u8* flags;
    /* 0x10 */ u8 pad10[0x08];
    /* 0x18 */ s16* headings;
} SnowSurfaceCourse;

typedef struct {
    /* 0x000 */ SVECTOR verts[73];
    /* 0x248 */ s32 pad248;
    /* 0x24C */ u8 polys[74][4];
} SnowTileTemplate;

typedef struct {
    /* 0x00 */ u8 pad00[0x10];
    /* 0x10 */ SVECTOR localNormal;
} SnowNormalWork;

extern SnowSurfaceCourse* g_SnowSurfaceCourse;
extern s16 g_SnowCurveAngle;
extern MATRIX g_SnowSegmentMatrix;
extern SnowTileTemplate g_SnowTileTemplates[];

s32 SnowPlaneHeight(SVECTOR* p, SVECTOR* v0, SVECTOR* v1, SVECTOR* v2) {
    s32 dy1;
    s32 dz2;
    s32 dy2;
    s32 dz1;
    s32 termX;
    s32 dx2;
    s32 dx1;
    s32 ny;
    s32 termZ;

    dy1 = v0->vy - v1->vy;
    dz2 = v0->vz - v2->vz;
    dy2 = v0->vy - v2->vy;
    dz1 = v0->vz - v1->vz;
    termX = (dy1 * dz2 - dy2 * dz1) * (v0->vx - p->vx);

    dx2 = v0->vx - v2->vx;
    dx1 = v0->vx - v1->vx;
    ny = dz1 * dx2 - dz2 * dx1;
    termZ = (dx1 * dy2 - dx2 * dy1) * (v0->vz - p->vz);

    if (ny != 0) {
        ny = (termX + termZ) / ny;
    }
    return ny + v0->vy;
}

s32 SnowCalcCourseHeading(SVECTOR* pos, SnowCurveSegment* seg) {
    s32 curve = seg->curve;

    if (curve > 0) {
        g_SnowCurveAngle = -ratan2(pos->vz, curve + pos->vx);
    } else if (curve < 0) {
        g_SnowCurveAngle = ratan2(pos->vz, seg->width - pos->vx - curve);
    } else {
        g_SnowCurveAngle = 0;
    }
    return (s16)(g_SnowSurfaceCourse->headings[g_SnowSegment] + g_SnowCurveAngle);
}

void SnowNormalToAngles(SVECTOR* normal, SVECTOR* angles) {
    angles->vx = ratan2(-normal->vz, normal->vy);
    angles->vy = 0;
    angles->vz = ratan2(normal->vx, normal->vy);
}

void SnowCalcSurfaceNormal(s32 segment, s32 polyIdx, SVECTOR* outNormal, SnowNormalWork* work) {
    u8 type;
    u8* poly;
    SVECTOR* verts;
    SVECTOR* v0;
    SVECTOR* v1;
    SVECTOR* v2;
    s32 dy01;
    s32 dz01;
    s32 dy12;
    s32 dz12;
    s32 dx12;
    s32 dx01;

    if (polyIdx < 0) {
        return;
    }

    type = g_SnowSurfaceCourse->tileTypes[segment];
    poly = g_SnowTileTemplates[type].polys[polyIdx];
    verts = g_SnowTileTemplates[type].verts;

    v0 = &verts[poly[0]];
    v1 = &verts[poly[1]];
    v2 = &verts[poly[2]];

    dy01 = v1->vy - v0->vy;
    dz01 = v1->vz - v0->vz;
    dy12 = v2->vy - v1->vy;
    dz12 = v2->vz - v1->vz;
    dx01 = v1->vx - v0->vx;
    dx12 = v2->vx - v1->vx;

    work->localNormal.vx = (dz01 * dy12 - dy01 * dz12) >> 3;
    work->localNormal.vy = (dz01 * dx12 - dx01 * dz12) >> 3;
    work->localNormal.vz = (dy01 * dx12 - dx01 * dy12) >> 3;

    ApplyMatrixSV(&g_SnowSegmentMatrix, &work->localNormal, outNormal);
}
