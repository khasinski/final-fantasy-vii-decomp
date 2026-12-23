//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "props.h"
#include "yaw.h"

typedef struct {
    /* 0x00 */ u8 pad00[0x20];
    /* 0x20 */ VECTOR velocity;
    /* 0x30 */ u8 pad30[0x10];
    /* 0x40 */ MATRIX turn;
} SnowSplitWork;

void SnowPropTreeFly(SnowProp* prop);
void SnowPropTreeFade(SnowProp* prop);
void SnowSplitTree(SnowProp* tree, u16 turn, s32 angle, SnowSplitWork* work);

// Moves the color of the tree halfway to white and back in 32 frames.
static inline void SnowPulseTree(SnowProp* prop) {
    s32 phase = prop->phase++ & 0x1F;

    if (phase > 0x10) {
        phase = 0x20 - phase;
    }
    prop->init.drawFlags = phase << 7;
}

// A hit tree breaks into two halves that fly to both sides.
void SnowPropTree(SnowProp* prop) {
    SnowProp* half;
    SnowPulseTree(prop);
    if (prop->hitFlags) {
        if (prop->hitFlags & SNOW_HIT_FAST) {
            prop->init.hitRadius = 0;
            SnowPlaySfx(3, SNOW_SFX_TREE, 0);
            prop->velocity.vy = -0x20000;
            prop->init.update = SnowPropTreeFly;
            prop->velocity.vx = prop->hitVx >> 1;
            prop->velocity.vz = prop->hitVz >> 1;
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
    SnowPulseTree(prop);
    prop->init.pos.vy += prop->velocity.vy;
    if (prop->init.pos.vy > SNOW_PROP_GROUND(prop)) {
        prop->active = 0;
    } else {
        prop->init.rot.pad = 0;
        prop->velocity.vy += SNOW_GRAVITY;
        prop->init.pos.vx += prop->velocity.vx;
        prop->init.pos.vz += prop->velocity.vz;
        prop->init.rot.vx += 0x20;
        if (prop->velocity.vy > 0x8000) {
            prop->fade++;
        }
    }
}

void SnowPropTreeFade(SnowProp* prop) {
    if (prop->timer++ > SNOW_FADE_DELAY) {
        if (prop->fade++ > SNOW_FADE_FRAMES) {
            prop->active = 0;
            return;
        }
    }
    SnowPulseTree(prop);
}

void SnowSplitTree(SnowProp* tree, u16 turn, s32 angle, SnowSplitWork* work) {
    SnowProp* half = SnowAllocProp();

    if (half) {
        *half = *tree;
        half->init.rot.pad = 0;
        half->init.rot.vy = turn + half->init.rot.vy;
        SnowYawMatrix(angle, &work->turn);
        ApplyMatrixLV(&work->turn, &tree->velocity, &work->velocity);
        half->velocity.vx = work->velocity.vx;
        half->velocity.vz = work->velocity.vz;
    }
}

void SnowPropTreeSway(SnowProp* prop) {
    SnowPulseTree(prop);
    if (prop->hitFlags) {
        if (prop->hitFlags & SNOW_HIT_FAST) {
            prop->init.hitRadius = 0;
            SnowPlaySfx(3, SNOW_SFX_TREE, 0);
            prop->velocity.vy = -0x20000;
            prop->init.update = SnowPropTreeFly;
            prop->velocity.vx = prop->hitVx >> 1;
            prop->velocity.vz = prop->hitVz >> 1;
        } else {
            prop->init.update = SnowPropTreeFade;
        }
    }
}
