//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "common.h"

typedef struct SnowProp {
    u8 active;
    u8 hitFlags;
    s16 id;
    u8 pad04[0xC];
    s32 scale;
    u8 pad14[0x70];
    s16 timer;
    u16 animTimer;
    s16 pad88;
    s16 fadeTimer;
} SnowProp;

void SnowPropTreeFade(SnowProp* p) {
    s32 phase;

    if (p->timer++ >= 0x3D) {
        if (p->fadeTimer++ >= 0x1F) {
            p->active = 0;
            return;
        }
    }
    phase = p->animTimer++ & 0x1F;
    if (phase > 0x10) {
        phase = 0x20 - phase;
    }
    p->scale = phase << 7;
}
