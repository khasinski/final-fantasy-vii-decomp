//! PSYQ=3.3 CC1=2.7.2 COMM=true FORCE_ADDR=true

#include "submar.h"

// Puts the player at the start of the level and moves the camera from afar to its place.
void SubStartPlayer(SubPlayerStart* start) {
    s32 unused; // only takes its place on the stack, as in the original
    SubCamPreset* preset;
    s32 src;
    s32 dst;
    s32 x;
    s32 z;
    s32 i;
    s32 speed;

    g_SubPlayer.pos.vx = SUB_CELLS_TO_POS(start->x);
    g_SubPlayer.pos.vy = SUB_CELLS_TO_POS(start->y);
    g_SubPlayer.pos.vz = SUB_CELLS_TO_POS(start->z);
    g_SubPlayer.hp = start->hp;
    g_SubPlayer.heading.vx = g_SubPlayer.rot.vx = start->rx;
    g_SubPlayer.heading.vy = g_SubPlayer.rot.vy = start->ry;
    g_SubPlayer.heading.vz = g_SubPlayer.rot.vz = start->rz;
    g_SubPlayer.moveRot.vy = start->ry;
    g_SubPlayer.camera = start->camera;
    g_SubPlayer.farCamera = 0;

    preset = &g_SubCamPresets[start->camera];
    g_SubPlayer.camRot.vx = preset->rx;
    g_SubPlayer.camRot.vy = preset->ry;
    g_SubPlayer.camRot.vz = preset->rz;
    g_SubPlayer.camDist = preset->dist;
    g_SubPlayer.camMode = preset->mode;
    g_SubFov = preset->fov;
    g_SubTubeSide = preset->tubeSide;
    g_SubTubeUp = preset->tubeUp;
    g_SubSonarRange = preset->sonarRange;
    g_SubSonarWidth = preset->sonarWidth;
    g_SubSonarSpeed = preset->sonarSpeed;

    x = g_SubPlayer.pos.vx >> 12;
    z = g_SubPlayer.pos.vz >> 12;
    x = (x + SUB_SEA_HALF) / SUB_CELL_SIZE;
    z = (SUB_SEA_HALF - z) / SUB_CELL_SIZE;
    g_SubPlayer.cell = z * SUB_MAP_SIDE + x;
    g_SubPlayer.speed = g_SubSpeeds[g_SubPlayer.speedLevel];
    g_SubPlayer.model = &g_SubModels[start->model];

    dst = g_SubPlayer.camRot.vx;
    src = dst - 0x200;
    g_SubCamInterp.srcRot.vx = src;
    g_SubCamInterp.dstRot.vx = dst;
    g_SubCamInterp.diffRot.vx = 0x200;
    src = g_SubPlayer.camRot.vy;
    g_SubCamInterp.srcRot.vy = src;
    g_SubCamInterp.dstRot.vy = src;
    g_SubCamInterp.diffRot.vy = 0x1000;
    src = g_SubPlayer.camRot.vz;
    g_SubCamInterp.srcRot.vz = src;
    g_SubCamInterp.dstRot.vz = src;
    g_SubCamInterp.diffRot.vz = 0;
    dst = g_SubPlayer.camDist;
    src = 0x800;
    g_SubCamInterp.srcDist = src;
    g_SubCamInterp.dstDist = dst;
    g_SubCamInterp.diffDist = dst - src;
    dst = g_SubFov;
    src = 0x800;
    g_SubCamInterp.srcFov = src;
    g_SubCamInterp.dstFov = dst;
    g_SubCamInterp.diffFov = dst - src;
    g_SubCamInterp.interpT = 0;
    g_SubCamInterp.interpStep = 0x20;
    g_SubCamInterp.active = 1;

    speed = start->speed;
    for (i = 0; i < SUB_SPEEDS; i++) {
        g_SubSpeeds[i] = speed * g_SubSpeeds[i] / 16;
    }
#ifndef RETAIL_JP
    g_SubPlayer.alerts = 0;
    g_SubPlayer.lastTurn = SUB_TURN_RIGHT;
#endif
}
