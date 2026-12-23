//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "common.h"

typedef struct SnowProp {
    u8 active;
    u8 hitFlags;
    s16 id;
    s16 frameA;
    s16 frameB;
    u8 pad08[0x7C];
    s16 timer;
    s16 pad86;
    s16 pad88;
    s16 fadeTimer;
} SnowProp;

extern void SnowPropMoogleAnim(SnowProp*);

void SnowPropMoogleFade(SnowProp* p) {
    if (p->timer++ >= 0x3D) {
        if (p->fadeTimer++ >= 0x1F) {
            p->active = 0;
        }
    }
    if (p->frameA - 0xEA == 2) {
        SnowPropMoogleAnim(p);
    }
}
