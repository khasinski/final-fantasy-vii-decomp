//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "props.h"
#include "snow.h"

void SnowPlaySfx(s32 channel, s32 sound, s32 volume);

#ifndef SNOW_SECOND_COURSE
extern s32 g_SnowRunTime;

void SnowPropBounce(SnowProp* prop);
void SnowPropSnowmanFade(SnowProp* prop);
void SnowSpawnThrown(s16 section, s32 angle, SnowPos* pos, SnowPos* velocity);
#endif

#ifndef SNOW_SECOND_COURSE
void SnowPropSnowman(SnowProp* prop) {
    SnowProp* piece;

    if (prop->hitFlags) {
        if (prop->hitFlags & 2) {
            prop->init.hitRadius = 0;
            SnowPlaySfx(3, 0xF0, 0);
            prop->velX = -0x24C0;
            prop->velZ = -0x3480;
            prop->velY = -0x24000;
            prop->init.hitRadius = 0;
            prop->init.update = SnowPropBounce;
            prop->init.model++;
            piece = SnowAllocProp();
            if (piece) {
                *piece = *prop;
                piece->velX = -prop->velZ;
                prop->velY = -0x24800;
                piece->velZ = prop->velX;
                piece->init.model = prop->init.model + 1;
                piece = SnowAllocProp();
                if (piece) {
                    *piece = *prop;
                    piece->velX = prop->velZ;
                    prop->velY = -0x23800;
                    piece->velZ = -prop->velX;
                    piece->init.model = prop->init.model + 2;
                    if ((g_SnowRunTime & 0xF0000) == 0x70000) {
                        SnowSpawnThrown(prop->section, g_SnowRider.heading + 0x800, &prop->init.pos, (SnowPos*)&prop->velX);
                    }
                }
            }
        } else {
            prop->init.update = SnowPropSnowmanFade;
        }
    }
}
#endif

void SnowPropBounce(SnowProp* prop) {
    if (prop->timer++ > 40) {
        if (prop->fade++ > 30) {
            prop->active = 0;
            return;
        }
    }
    prop->init.pos.x += prop->velX;
    prop->init.pos.y += prop->velY;
    prop->init.pos.z += prop->velZ;
    prop->velY += 4096;
}

#ifndef SNOW_SECOND_COURSE
// Every kind of prop has its own copy of the routine that blinks and
// removes it after a hit.
void SnowPropSnowmanFade(SnowProp* prop) {
    if (prop->timer++ > 60 && prop->fade++ > 30) {
        prop->active = 0;
    }
}
#endif
