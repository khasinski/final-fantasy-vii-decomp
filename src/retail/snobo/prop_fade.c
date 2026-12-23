//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include <common.h>

typedef struct {
    /* 0x00 */ u8 active;
    /* 0x01 */ u8 hitFlags;
    /* 0x02 */ u8 pad02[0x12];
    /* 0x14 */ s16 unk14;
    /* 0x16 */ u8 pad16[0x6E];
    /* 0x84 */ s16 timer;
    /* 0x86 */ s16 pad86[2];
    /* 0x8A */ s16 fadeTimer;
} SnowFadeProp;

void SnowPlaySfx(s32 channel, s32 sound, s32 arg2);

void SnowPropFadeOut(SnowFadeProp* prop) {
    if (prop->timer != 0) {
        prop->timer--;
        if (prop->hitFlags & 2) {
            SnowPlaySfx(2, 0xF0, 0);
            prop->hitFlags = 0;
            prop->unk14 = 0;
        }
    } else {
        prop->unk14 = 0;
        if (prop->fadeTimer++ > 30) {
            prop->active = 0;
        }
    }
}
