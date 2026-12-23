//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include <common.h>

typedef struct {
    /* 0x00 */ u8 active;
    /* 0x01 */ u8 hitFlags;
    /* 0x02 */ s16 triggerId;
    /* 0x04 */ s16 unk04;
    /* 0x06 */ u16 frameId;
    /* 0x08 */ u8 pad08[0x0C];
    /* 0x14 */ s16 timer;
    /* 0x16 */ u8 pad16[0x16];
    /* 0x2C */ s32 posY;
    /* 0x30 */ u8 pad30[0x08];
    /* 0x38 */ void (*update)(void*);
    /* 0x3C */ u8 pad3C[0x08];
    /* 0x44 */ s32 baseY;
    /* 0x48 */ s32 hopTimer;
    /* 0x4C */ u8 pad4C[0x24];
    /* 0x70 */ s32 velY;
} SnowProp;

extern s16 g_SnowTriggerId;

void SnowPropHitBounce(void* prop);
void SnowPropHitOther(void* prop);
void SnowPropTriggered(void* prop);

void SnowPropHopWait(SnowProp* prop) {
    if (prop->hitFlags & 2) {
        prop->timer = 0;
        prop->update = SnowPropHitBounce;
        return;
    }

    if (prop->hopTimer > 0) {
        prop->frameId = 0x106;
        if (prop->hitFlags & 1) {
            prop->update = SnowPropHitOther;
            return;
        }
    } else if (prop->hopTimer < 0) {
        prop->frameId = 0x10B;
        prop->posY += prop->velY;
        prop->velY += 0x1000;
        if (prop->velY > 0 && prop->posY >= prop->baseY) {
            prop->posY = prop->baseY;
            prop->hopTimer = 0x10;
        }
    } else {
        if (g_SnowTriggerId == prop->triggerId) {
            prop->update = SnowPropTriggered;
            prop->baseY = 0xE;
            prop->hopTimer = 0;
            g_SnowTriggerId = 0;
        } else {
            prop->velY = -0x8000;
        }
    }

    prop->hopTimer--;
}
