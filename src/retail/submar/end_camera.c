//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include "submar.h"

// Moves the camera far behind the submarine when the battle is over.
void SubStartEndCamera(void) {
    s32 src;
    s32 dst;

    src = g_SubPlayer.camRot.vx;
    g_SubCamInterp.srcRot.vx = src;
    g_SubCamInterp.dstRot.vx = dst = -0x200;
    g_SubCamInterp.diffRot.vx = dst - src;
    src = g_SubPlayer.camRot.vy;
    g_SubCamInterp.srcRot.vy = src;
    g_SubCamInterp.dstRot.vy = src;
    g_SubCamInterp.diffRot.vy = 0x1000;
    src = g_SubPlayer.camRot.vz;
    g_SubCamInterp.srcRot.vz = src;
    g_SubCamInterp.dstRot.vz = src;
    g_SubCamInterp.diffRot.vz = 0;
    src = g_SubPlayer.camDist;
    g_SubCamInterp.srcDist = src;
    dst = 0x2800;
    g_SubCamInterp.dstDist = dst;
    g_SubCamInterp.diffDist = dst - src;
    src = g_SubFov;
    g_SubCamInterp.srcFov = src;
    dst = 0x200;
    g_SubCamInterp.dstFov = dst;
    g_SubCamInterp.diffFov = dst - src;
    g_SubCamInterp.interpT = 0;
    g_SubCamInterp.interpStep = 0x10;
    g_SubCamInterp.active = 1;
}
