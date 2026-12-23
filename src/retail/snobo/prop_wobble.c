//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include <common.h>
#include <libgte.h>

typedef struct {
    /* 0x00 */ u8 active;
    /* 0x01 */ u8 pad01[0x1D];
    /* 0x1E */ s16 rotZ;
    /* 0x20 */ u8 pad20[0x04];
    /* 0x24 */ s16 unk24;
    /* 0x26 */ u8 pad26[0x5E];
    /* 0x84 */ s16 timer;
    /* 0x86 */ s16 pad86[2];
    /* 0x8A */ s16 fadeTimer;
} SnowWobbleProp;

void SnowPropWobble(SnowWobbleProp* prop) {
    prop->rotZ = -rsin(rsin(prop->timer << 5) >> 4) >> 3;
    prop->unk24 = 0;
    if (prop->timer++ > 120) {
        if (prop->fadeTimer++ > 30) {
            prop->active = 0;
        }
    }
}
