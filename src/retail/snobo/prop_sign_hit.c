//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "common.h"

typedef struct SnowProp {
    u8 active;
    u8 hitFlags;
    s16 id;
    u8 pad04[0x10];
    s16 hitRadius;
    u8 pad16[0x6E];
    s16 timer;
    s16 pad86;
    s16 pad88;
    s16 fadeTimer;
} SnowProp;

extern void SnowPlaySfx(s32, s32, s32);

void SnowPropSignHit(SnowProp* p) {
    if (p->timer != 0) {
        if (p->timer++ >= 0x3D) {
            if (p->fadeTimer++ >= 0x1F) {
                p->active = 0;
            }
        }
    } else if (p->hitFlags != 0) {
        if (p->hitFlags & 2) {
            p->hitRadius = 0;
            SnowPlaySfx(2, 0x10C, 0);
        }
        p->timer = 1;
    }
}
