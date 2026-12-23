//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include <common.h>

typedef struct {
    /* 0x00 */ u8 pad00;
    /* 0x01 */ u8 hitFlags;
    /* 0x02 */ u8 pad02[0x12];
    /* 0x14 */ s16 timer;
    /* 0x16 */ u8 pad16[0x22];
    /* 0x38 */ void (*update)(void*);
} SnowProp;

void SnowPlaySfx(s32 ch, s32 sfx, s32 vol);
void SnowPropFall(void* prop);
void SnowPropIdle(void* prop);

void SnowPropHitCheck(SnowProp* prop) {
    if (prop->hitFlags != 0) {
        if (prop->hitFlags & 2) {
            prop->timer = 0;
            prop->update = SnowPropFall;
            SnowPlaySfx(1, 0x10C, 0x7F);
        } else {
            prop->update = SnowPropIdle;
        }
    }
}
