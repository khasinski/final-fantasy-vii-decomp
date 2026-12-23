//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include <common.h>

typedef struct {
    /* 0x00 */ u8 active;
    /* 0x01 */ u8 hitFlags;
    /* 0x02 */ u8 pad02[0x0A];
    /* 0x0C */ s32 scaleFlag;
    /* 0x10 */ s32 scaleVal;
    /* 0x14 */ s16 timer;
    /* 0x16 */ u8 pad16[0x16];
    /* 0x2C */ s32 posY;
    /* 0x30 */ s32 posZ;
    /* 0x34 */ s32 groundY;
    /* 0x38 */ void (*update)(void*);
    /* 0x3C */ u8 pad3C[0x34];
    /* 0x70 */ s32 velY;
    /* 0x74 */ u8 pad74[0x10];
    /* 0x84 */ s16 stateTimer;
    /* 0x86 */ s16 sfxPlayed;
} SnowProp;

void SnowPlaySfx(s32 ch, s32 sfx, s32 vol);
void SnowPropLanded(void* prop);

void SnowPropDropBounce(SnowProp* prop) {
    if (prop->stateTimer++ < 8) {
        prop->scaleFlag = 1;
        prop->scaleVal = (8 - prop->stateTimer) << 7;
    } else {
        prop->scaleFlag = 0;
    }

    prop->velY += 0x1000;
    prop->posY += prop->velY;
    if (prop->posY > prop->groundY) {
        prop->update = SnowPropLanded;
        prop->stateTimer = 0x3C;
    }

    if (prop->sfxPlayed == 0 && prop->posY > prop->groundY - 0x20000) {
        SnowPlaySfx(3, 0x1AB, 0);
        prop->sfxPlayed = 1;
    }

    if (prop->hitFlags & 2) {
        SnowPlaySfx(2, 0xF0, 0);
        prop->hitFlags = 0;
        prop->timer = 0;
    }
}
