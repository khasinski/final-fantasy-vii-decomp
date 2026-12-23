//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "props.h"
#include "snow.h"

extern s32 g_SnowRunTime;

void SnoboPlayChannelSfx(s32 channel, s32 sound, s32 pan);
void SnowPropBounce(SnowProp* prop);
void SnowPropSnowmanFade(SnowProp* prop);
void SnowSpawnThrown(s16 section, s32 angle, SnowPos* pos, SnowPos* velocity);

void SnowPropSnowman(SnowProp* prop) {
    SnowProp* piece;

    if (prop->hitFlags) {
        if (prop->hitFlags & 2) {
            prop->init.hitRadius = 0;
            SnoboPlayChannelSfx(3, 0xF0, 0);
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
