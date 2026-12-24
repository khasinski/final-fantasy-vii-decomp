//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "props.h"
#include "yaw.h"

// A part of the crystals and a work area behind it, in the scratchpad.
#define SNOW_SPLIT_CRYSTAL ((SnowProp*)((u8*)SNOW_SCRATCH + 0x98))

void SnowPropCrystalFly(SnowProp* prop);
void SnowPropCrystalFade(SnowProp* prop);
void SnowSplitCrystal(SnowProp* tree, u16 turn, s32 angle, SnowWork* work);

// Moves the color of the crystals halfway to white and back in 32 frames.
static inline void SnowPulseCrystal(SnowProp* prop) {
    s32 phase = prop->phase++ & 0x1F;

    if (phase > 0x10) {
        phase = 0x20 - phase;
    }
    prop->init.drawFlags = phase << 7;
}

// Hit crystals break into three parts. One flies the way of the rider and the others to both sides of it.
void SnowPropCrystal(SnowProp* prop) {
    SnowProp* half;
    SnowPulseCrystal(prop);
    if (prop->hitFlags) {
        if (prop->hitFlags & SNOW_HIT_FAST) {
            prop->init.hitRadius = 0;
            SnowPlaySfx(3, SNOW_SFX_CRYSTAL, 0);
            prop->velocity.vy = -0x20000;
            prop->init.update = SnowPropCrystalFly;
            prop->velocity.vx = prop->hitVx >> 1;
            prop->velocity.vz = prop->hitVz >> 1;
            prop->init.model++;
            half = SNOW_SPLIT_CRYSTAL;
            *half = *prop;
            half->init.model++;
            SnowSplitCrystal(half, 0, -0x300, (SnowWork*)(half + 1));
            SnowSplitCrystal(half, 0x800, 0x300, (SnowWork*)(half + 1));
        } else {
            prop->init.update = SnowPropCrystalFade;
        }
    }
}

void SnowPropCrystalFly(SnowProp* prop) {
    SnowPulseCrystal(prop);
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

void SnowPropCrystalFade(SnowProp* prop) {
    if (prop->timer++ > SNOW_FADE_DELAY) {
        if (prop->fade++ > SNOW_FADE_FRAMES) {
            prop->active = 0;
            return;
        }
    }
    SnowPulseCrystal(prop);
}

void SnowSplitCrystal(SnowProp* tree, u16 turn, s32 angle, SnowWork* work) {
    SnowProp* half = SnowAllocProp();

    if (half) {
        *half = *tree;
        half->init.rot.pad = 0;
        half->init.rot.vy = turn + half->init.rot.vy;
        SnowYawMatrix(angle, &work->matrix);
        ApplyMatrixLV(&work->matrix, &tree->velocity, &work->vector);
        half->velocity.vx = work->vector.vx;
        half->velocity.vz = work->vector.vz;
    }
}

void SnowPropCrystalSway(SnowProp* prop) {
    SnowPulseCrystal(prop);
    if (prop->hitFlags) {
        if (prop->hitFlags & SNOW_HIT_FAST) {
            prop->init.hitRadius = 0;
            SnowPlaySfx(3, SNOW_SFX_CRYSTAL, 0);
            prop->velocity.vy = -0x20000;
            prop->init.update = SnowPropCrystalFly;
            prop->velocity.vx = prop->hitVx >> 1;
            prop->velocity.vz = prop->hitVz >> 1;
        } else {
            prop->init.update = SnowPropCrystalFade;
        }
    }
}
