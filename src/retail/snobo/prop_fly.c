//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include "snow.h"

typedef struct SnowProp SnowProp;
typedef void (*SnowPropUpdate)(SnowProp* prop);

struct SnowProp {
    /* 0x00 */ u8 active;
    /* 0x01 */ u8 hitFlags;
    /* 0x02 */ s16 eventId;
    /* 0x04 */ u8 pad04[0x10];
    /* 0x14 */ s16 unk14;
    /* 0x16 */ u8 pad16[0x08];
    /* 0x1E */ s16 rotZ;
    /* 0x20 */ u8 pad20[0x04];
    /* 0x24 */ s16 unk24;
    /* 0x26 */ s16 pad26;
    /* 0x28 */ s32 posX;
    /* 0x2C */ s32 posY;
    /* 0x30 */ s32 posZ;
    /* 0x34 */ s32 groundY;
    /* 0x38 */ SnowPropUpdate update;
    /* 0x3C */ u8 pad3C[0x30];
    /* 0x6C */ s32 velX;
    /* 0x70 */ s32 velY;
    /* 0x74 */ s32 velZ;
    /* 0x78 */ s32 pad78;
    /* 0x7C */ s32 hitVx;
    /* 0x80 */ s32 hitVz;
    /* 0x84 */ s16 timer;
    /* 0x86 */ s16 pad86[2];
    /* 0x8A */ s16 fadeTimer;
};

extern s16 g_SnowEventCount;
extern s16 g_SnowPropDefaultId;

void SnowPlaySfx(s32 channel, s32 sound, s32 arg2);
void SnowPropFlyOut(SnowProp* prop);
void SnowPropFallen(SnowProp* prop);

void SnowPropHitCheck(SnowProp* prop) {
    if (prop->hitFlags) {
        g_SnowEventCount = prop->eventId;
        if (prop->hitFlags & 2) {
            prop->velX = prop->hitVx;
            prop->velY = -0x28000;
            prop->velZ = prop->hitVz;
            SnowPlaySfx(3, 0xF0, 0);
            prop->unk14 = 0;
            prop->update = SnowPropFlyOut;
        } else {
            prop->update = SnowPropFallen;
        }
    }
}

void SnowPropFlyOut(SnowProp* prop) {
    if (prop->posY > prop->groundY) {
        prop->active = 0;
        return;
    }

    prop->unk24 = 0;
    prop->eventId = g_SnowPropDefaultId;
    prop->posX += prop->velX;
    prop->posY += prop->velY;
    prop->posZ += prop->velZ;
    prop->velY += 4096;
    prop->rotZ -= 32;
    if (prop->velY > 0) {
        prop->fadeTimer++;
    }
}
