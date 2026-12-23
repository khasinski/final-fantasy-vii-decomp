//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "props.h"

struct SnowSplitWork;

void SnoboPlayChannelSfx(s32 channel, s32 sound, s32 pan);
void SnowPropTreeFly(SnowProp* prop);
void SnowPropTreeFade(SnowProp* prop);
void SnowSplitTree(SnowProp* tree, u16 turn, s32 angle, struct SnowSplitWork* work);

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
            SnoboPlayChannelSfx(3, 0x189, 0);
            prop->velY = -0x20000;
            prop->init.update = SnowPropTreeFly;
            prop->velX = prop->hitVx >> 1;
            prop->velZ = prop->hitVz >> 1;
            prop->init.model++;
            half = (SnowProp*)0x1F800098;
            *half = *prop;
            half->init.model++;
            SnowSplitTree(half, 0, -0x300, (struct SnowSplitWork*)(half + 1));
            SnowSplitTree(half, 0x800, 0x300, (struct SnowSplitWork*)(half + 1));
        } else {
            prop->init.update = SnowPropTreeFade;
        }
    }
}
