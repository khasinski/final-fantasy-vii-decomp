//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include <common.h>
#include <libgte.h>

typedef struct {
    /* 0x00 */ u8 pad00[0x10];
    /* 0x10 */ SVECTOR target;
    /* 0x18 */ u8 pad18[0x28];
    /* 0x40 */ MATRIX mat;
} SnowCamWork;

typedef struct {
    SVECTOR rot;
    SVECTOR pos;
} SnowCamRig;

typedef struct {
    SVECTOR rot;
    SVECTOR offset;
} SnowCamPreset;

typedef struct {
    u8 pad00[0x24];
    VECTOR position;
} SnowRiderPos;

typedef struct {
    s32 x, y, z;
} SnowOrigin;

extern SnowRiderPos g_SnowRider;
extern SnowOrigin g_SnowSegmentOrigin;
extern u16 g_SnowSegYaw;
extern SnowCamPreset g_SnowCamPreset;
extern SnowCamRig g_SnowCamRig;
extern MATRIX g_SnowViewMat;

void SnowCalcCameraFixed(SnowCamWork* work) {
    u16 yaw = g_SnowSegYaw;

    g_SnowCamRig.pos.vx = (g_SnowRider.position.vx >> 12) - g_SnowSegmentOrigin.x;
    g_SnowCamRig.pos.vy = (g_SnowRider.position.vy >> 12) - g_SnowSegmentOrigin.y;
    g_SnowCamRig.pos.vz = (g_SnowRider.position.vz >> 12) - g_SnowSegmentOrigin.z;

    g_SnowCamRig.rot.vx = g_SnowCamPreset.rot.vx;
    g_SnowCamRig.rot.vy = (g_SnowCamPreset.rot.vy - yaw) & 0xFFF;
    g_SnowCamRig.rot.vz = g_SnowCamPreset.rot.vz;

    RotMatrix(&g_SnowCamRig.rot, &work->mat);
    ApplyMatrixSV(&work->mat, &g_SnowCamRig.pos, &work->target);

    work->mat.t[0] = g_SnowCamPreset.offset.vx - work->target.vx;
    work->mat.t[1] = g_SnowCamPreset.offset.vy - work->target.vy;
    work->mat.t[2] = g_SnowCamPreset.offset.vz - work->target.vz;

    g_SnowViewMat = work->mat;
}
