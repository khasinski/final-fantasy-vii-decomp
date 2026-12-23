//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "props.h"
#include "yaw.h"

typedef struct {
    /* 0x00 */ u8 pad00[0x20];
    /* 0x20 */ VECTOR velocity;
    /* 0x30 */ u8 pad30[0x10];
    /* 0x40 */ MATRIX turn;
} SnowSplitWork;

void SnowPlaySfx(s32 channel, s32 sound, s32 volume);
void SnowPropTreeFly(SnowProp* prop);
void SnowPropTreeFade(SnowProp* prop);
void SnowSplitTree(SnowProp* tree, u16 turn, s32 angle, SnowSplitWork* work);

// A hit tree breaks into two halves that fly to both sides.
void SnowPropTree(SnowProp* prop) {
    SnowProp* half;
    s32 phase;

    phase = prop->phase++ & 0x1F;
    if (phase > 0x10) {
        phase = 0x20 - phase;
    }
    prop->init.drawFlags = phase << 7;
    if (prop->hitFlags) {
        if (prop->hitFlags & 2) {
            prop->init.hitRadius = 0;
            SnowPlaySfx(3, 0x189, 0);
            prop->velY = -0x20000;
            prop->init.update = SnowPropTreeFly;
            prop->velX = prop->hitVx >> 1;
            prop->velZ = prop->hitVz >> 1;
            prop->init.model++;
            half = (SnowProp*)0x1F800098;
            *half = *prop;
            half->init.model++;
            SnowSplitTree(half, 0, -0x300, (SnowSplitWork*)(half + 1));
            SnowSplitTree(half, 0x800, 0x300, (SnowSplitWork*)(half + 1));
        } else {
            prop->init.update = SnowPropTreeFade;
        }
    }
}

void SnowPropTreeFly(SnowProp* prop) {
    s32 phase;

    phase = prop->phase++ & 0x1F;
    if (phase > 0x10) {
        phase = 0x20 - phase;
    }
    prop->init.drawFlags = phase << 7;
    prop->init.pos.y += prop->velY;
    if (prop->init.pos.y > prop->init.ground) {
        prop->active = 0;
    } else {
        prop->init.rot.pad = 0;
        prop->velY += 0x1000;
        prop->init.pos.x += prop->velX;
        prop->init.pos.z += prop->velZ;
        prop->init.rot.vx += 0x20;
        if (prop->velY > 0x8000) {
            prop->fade++;
        }
    }
}

void SnowPropTreeFade(SnowProp* prop) {
    s32 phase;

    if (prop->timer++ >= 0x3D) {
        if (prop->fade++ >= 0x1F) {
            prop->active = 0;
            return;
        }
    }
    phase = prop->phase++ & 0x1F;
    if (phase > 0x10) {
        phase = 0x20 - phase;
    }
    prop->init.drawFlags = phase << 7;
}

void SnowSplitTree(SnowProp* tree, u16 turn, s32 angle, SnowSplitWork* work) {
    SnowProp* half = SnowAllocProp();

    if (half) {
        *half = *tree;
        half->init.rot.pad = 0;
        half->init.rot.vy = turn + half->init.rot.vy;
        SnowYawMatrix(angle, &work->turn);
        ApplyMatrixLV(&work->turn, (VECTOR*)&tree->velX, &work->velocity);
        half->velX = work->velocity.vx;
        half->velZ = work->velocity.vz;
    }
}

void SnowPropTreeSway(SnowProp* prop) {
    s32 phase;

    phase = prop->phase++ & 0x1F;
    if (phase > 0x10) {
        phase = 0x20 - phase;
    }
    prop->init.drawFlags = phase << 7;
    if (prop->hitFlags) {
        if (prop->hitFlags & 2) {
            prop->init.hitRadius = 0;
            SnowPlaySfx(3, 0x189, 0);
            prop->velY = -0x20000;
            prop->init.update = SnowPropTreeFly;
            prop->velX = prop->hitVx >> 1;
            prop->velZ = prop->hitVz >> 1;
        } else {
            prop->init.update = SnowPropTreeFade;
        }
    }
}
