//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include <common.h>

typedef struct {
    /* 0x00 */ s16 rx;
    /* 0x02 */ s16 ry;
    /* 0x04 */ s16 rz;
    /* 0x06 */ s16 pad06;
    /* 0x08 */ s32 dist;
    /* 0x0C */ s32 fov;
    /* 0x10 */ s32 mode0;
    /* 0x14 */ s32 relYawFlag;
    /* 0x18 */ s32 p0;
    /* 0x1C */ s32 p1;
    /* 0x20 */ s32 p2;
    /* 0x24 */ s32 p3;
    /* 0x28 */ s32 p4;
    /* 0x2C */ s32 pad2C;
} SubCamPreset;

typedef struct {
    /* 0x00 */ s16 srcRx;
    /* 0x02 */ s16 srcRy;
    /* 0x04 */ s16 srcRz;
    /* 0x06 */ s16 pad06;
    /* 0x08 */ s16 dstRx;
    /* 0x0A */ s16 dstRy;
    /* 0x0C */ s16 dstRz;
    /* 0x0E */ s16 pad0E;
    /* 0x10 */ s16 diffRx;
    /* 0x12 */ s16 diffRy;
    /* 0x14 */ s16 diffRz;
    /* 0x16 */ s16 pad16;
    /* 0x18 */ s32 srcDist;
    /* 0x1C */ s32 dstDist;
    /* 0x20 */ s32 diffDist;
    /* 0x24 */ s32 srcFov;
    /* 0x28 */ s32 dstFov;
    /* 0x2C */ s32 diffFov;
    /* 0x30 */ s32 interpT;
    /* 0x34 */ s32 interpStep;
} SubCamInterp;

typedef struct {
    /* 0x00 */ s16 curRx;
    /* 0x02 */ s16 curRy;
    /* 0x04 */ s16 curRz;
    /* 0x06 */ s16 pad06;
    /* 0x08 */ s16 yawOffset;
    /* 0x0A */ u8 pad0A[0x26];
    /* 0x30 */ s32 curDist;
    /* 0x34 */ u8 pad34[0x1C];
    /* 0x50 */ s32 mode0;
    /* 0x54 */ s32 relYawFlag;
} SubCamState;

extern SubCamPreset g_SubCamPresets[];
extern SubCamInterp g_SubCamInterp;
extern SubCamState g_SubCam;
extern s32 g_SubCamCurFov;
extern s32 g_SubCamParam0;
extern s32 g_SubCamParam1;
extern s32 g_SubCamParam2;
extern s32 g_SubCamParam3;
extern s32 g_SubCamParam4;

void SubStartCameraPreset(s32 idx) {
    SubCamPreset* preset;
    s32 src;
    s32 dst;
    s32 diff;

    src = g_SubCam.curRx;
    if (g_SubCam.relYawFlag == 0) {
        if (g_SubCamPresets[idx].relYawFlag != 0) {
            src += g_SubCam.yawOffset;
        }
    } else {
        if (g_SubCamPresets[idx].relYawFlag == 0) {
            src -= g_SubCam.yawOffset;
        }
    }

    preset = &g_SubCamPresets[idx];
    g_SubCamInterp.srcRx = src;
    dst = preset->rx;
    g_SubCamInterp.dstRx = dst;
    diff = ((dst + 4096) & 0xFFF) - ((src + 4096) & 0xFFF);
    if (diff > 2048) {
        diff -= 4096;
    }
    if (diff < -2048) {
        diff += 4096;
    }
    g_SubCamInterp.diffRx = diff;

    src = g_SubCam.curRy;
    g_SubCamInterp.srcRy = src;
    dst = preset->ry;
    g_SubCamInterp.dstRy = dst;
    diff = ((dst + 4096) & 0xFFF) - ((src + 4096) & 0xFFF);
    if (diff > 2048) {
        diff -= 4096;
    }
    if (diff < -2048) {
        diff += 4096;
    }
    g_SubCamInterp.diffRy = diff;

    src = g_SubCam.curRz;
    g_SubCamInterp.srcRz = src;
    dst = preset->rz;
    g_SubCamInterp.dstRz = dst;
    diff = ((dst + 4096) & 0xFFF) - ((src + 4096) & 0xFFF);
    if (diff > 2048) {
        diff -= 4096;
    }
    if (diff < -2048) {
        diff += 4096;
    }
    g_SubCamInterp.diffRz = diff;

    src = g_SubCam.curDist;
    g_SubCamInterp.srcDist = src;
    dst = preset->dist;
    g_SubCamInterp.dstDist = dst;
    g_SubCamInterp.diffDist = dst - src;

    src = g_SubCamCurFov;
    g_SubCamInterp.srcFov = src;
    dst = preset->fov;
    g_SubCamInterp.interpT = 0;
    g_SubCamInterp.interpStep = 0x100;
    g_SubCamInterp.dstFov = dst;
    g_SubCamInterp.diffFov = dst - src;

    g_SubCam.mode0 = preset->mode0;
    g_SubCam.relYawFlag = preset->relYawFlag;
    g_SubCamParam0 = preset->p0;
    g_SubCamParam1 = preset->p1;
    g_SubCamParam2 = preset->p2;
    g_SubCamParam3 = preset->p3;
    g_SubCamParam4 = preset->p4;
}
