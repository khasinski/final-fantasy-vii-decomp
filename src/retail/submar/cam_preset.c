//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include "submar.h"

// Starts the way of the camera from where it is now to one of its presets.
void SubStartCameraPreset(s32 idx) {
    SubCamPreset* preset;
    s32 src;
    s32 dst;
    s32 diff;

    src = g_SubPlayer.camRot.vx;
    if (g_SubPlayer.camFixed == 0) {
        if (g_SubCamPresets[idx].fixed != 0) {
            src += g_SubPlayer.heading.vx;
        }
    } else {
        if (g_SubCamPresets[idx].fixed == 0) {
            src -= g_SubPlayer.heading.vx;
        }
    }

    preset = &g_SubCamPresets[idx];
    g_SubCamInterp.srcRot.vx = src;
    dst = preset->rx;
    g_SubCamInterp.dstRot.vx = dst;
    diff = ((dst + 4096) & 0xFFF) - ((src + 4096) & 0xFFF);
    if (diff > 2048) {
        diff -= 4096;
    }
    if (diff < -2048) {
        diff += 4096;
    }
    g_SubCamInterp.diffRot.vx = diff;

    src = g_SubPlayer.camRot.vy;
    g_SubCamInterp.srcRot.vy = src;
    dst = preset->ry;
    g_SubCamInterp.dstRot.vy = dst;
    diff = ((dst + 4096) & 0xFFF) - ((src + 4096) & 0xFFF);
    if (diff > 2048) {
        diff -= 4096;
    }
    if (diff < -2048) {
        diff += 4096;
    }
    g_SubCamInterp.diffRot.vy = diff;

    src = g_SubPlayer.camRot.vz;
    g_SubCamInterp.srcRot.vz = src;
    dst = preset->rz;
    g_SubCamInterp.dstRot.vz = dst;
    diff = ((dst + 4096) & 0xFFF) - ((src + 4096) & 0xFFF);
    if (diff > 2048) {
        diff -= 4096;
    }
    if (diff < -2048) {
        diff += 4096;
    }
    g_SubCamInterp.diffRot.vz = diff;

    src = g_SubPlayer.camDist;
    g_SubCamInterp.srcDist = src;
    dst = preset->dist;
    g_SubCamInterp.dstDist = dst;
    g_SubCamInterp.diffDist = dst - src;

    src = g_SubFov;
    g_SubCamInterp.srcFov = src;
    dst = preset->fov;
    g_SubCamInterp.interpT = 0;
    g_SubCamInterp.interpStep = 0x100;
    g_SubCamInterp.dstFov = dst;
    g_SubCamInterp.diffFov = dst - src;

    g_SubPlayer.camMode = preset->mode;
    g_SubPlayer.camFixed = preset->fixed;
    g_SubTubeSide = preset->tubeSide;
    g_SubTubeUp = preset->tubeUp;
    g_SubSonarRange = preset->sonarRange;
    g_SubSonarWidth = preset->sonarWidth;
    g_SubSonarSpeed = preset->sonarSpeed;
}
