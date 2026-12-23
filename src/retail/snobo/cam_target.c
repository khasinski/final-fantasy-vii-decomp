//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include "snow.h"

typedef struct {
    u16 sin;
    u16 cos;
} SnowSinCos;

typedef struct {
    /* 0x00 */ u8 pad00[0x08];
    /* 0x08 */ u8* tileTypes;
    /* 0x0C */ u8* flags;
    /* 0x10 */ u8 pad10[0x0C];
    /* 0x1C */ SnowPoint* points;
} SnowCamCourse;

typedef struct {
    /* 0x000 */ SVECTOR verts[73];
    /* 0x248 */ s32 pad248;
    /* 0x24C */ u8 polys[74][4];
} SnowTileTemplate;

typedef struct {
    /* 0x00 */ u8 pad00[0x04];
    /* 0x04 */ s16 curve;
    /* 0x06 */ s16 curveSpan;
    /* 0x08 */ u8 pad08[0x18];
    /* 0x20 */ s16 centerX;
    /* 0x22 */ u8 pad22[0x14];
    /* 0x36 */ s16 length;
} SnowCurveTile;

typedef struct {
    /* 0x00 */ u8 pad00[0x10];
    /* 0x10 */ SVECTOR target;
    /* 0x18 */ u8 pad18[0x28];
    /* 0x40 */ MATRIX mat;
} SnowCamTargetWork;

extern SnowCamCourse* g_SnowCamCourse;
extern SnowTileTemplate g_SnowTileTemplates[];
extern SnowPoint g_SnowSegmentOrigin;
extern s16 g_SnowCurveAngle;
extern SnowSinCos g_SnowSinCos[4096];
extern SVECTOR g_SnowCamRelPos;

void SnowCalcCameraTarget(SVECTOR* localPos, SnowCurveTile* tile, SnowCamTargetWork* work) {
    s16 seg;
    s32 curve;
    s32 baseY;
    SVECTOR* verts;
    s32 startY;
    s32 endY;
    s32 sinVal;
    s32 cosVal;
    SnowSinCos* sc;
    s32 angle;
    s32 targetY;
    s32 maxY;

    seg = g_SnowSegment;
    curve = tile->curve;
    baseY = g_SnowCamCourse->points[seg].y;
    verts = g_SnowTileTemplates[g_SnowCamCourse->tileTypes[seg]].verts;

    startY = ((baseY + (baseY + verts[6].vy)) >> 1) - g_SnowSegmentOrigin.y;
    {
        s32 y48 = baseY + verts[48].vy;
        s32 y42 = baseY + verts[42].vy;
        endY = ((y42 + y48) >> 1) - g_SnowSegmentOrigin.y;
    }

    if (curve != 0) {
        MATRIX* mat = &work->mat;
        s32 rotAngle = g_SnowCurveAngle;

        work->target.vy = 0;
        work->target.vz = 0;

        sc = &g_SnowSinCos[rotAngle & 0xfff];

        sinVal = sc->sin;
        cosVal = sc->cos;

        mat->m[0][1] = 0;
        mat->m[1][0] = 0;
        mat->m[1][1] = 0x1000;
        mat->m[1][2] = 0;
        mat->m[2][1] = 0;
        mat->m[0][2] = sinVal;
        mat->m[0][0] = cosVal;
        mat->m[2][2] = cosVal;
        mat->m[2][0] = -sinVal;

        if (curve > 0) {
            work->target.vx = curve + tile->centerX;
            ApplyMatrixSV(mat, &work->target, &work->target);
            work->target.vx -= curve;
        } else {
            curve = tile->centerX - curve;
            work->target.vx = -curve;
            ApplyMatrixSV(mat, &work->target, &work->target);
            work->target.vx += curve + tile->centerX;
        }

        angle = g_SnowCurveAngle < 0 ? -g_SnowCurveAngle : g_SnowCurveAngle;
        startY += ((endY - startY) * angle) / tile->curveSpan;
    } else {
        work->target.vx = tile->centerX;
        work->target.vz = localPos->vz;
        startY += ((endY - startY) * localPos->vz) / tile->length;
    }

    targetY = startY;
    endY = (g_SnowRider.position.vy >> 12) - g_SnowSegmentOrigin.y + 64;
    if (targetY > endY) {
        targetY = endY;
    }
    g_SnowCamRelPos.vy = targetY;
    g_SnowCamRelPos.vx = (g_SnowRider.position.vx >> 12) - g_SnowSegmentOrigin.x;
    g_SnowCamRelPos.vz = (g_SnowRider.position.vz >> 12) - g_SnowSegmentOrigin.z;
}
