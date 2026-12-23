//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "common.h"

typedef struct SnowProp {
    u8 active;
    u8 hitFlags;
    s16 id;
    s16 frameA;
    s16 frameB;
    u8 pad08[0xC];
    s16 hitRadius;
    u8 pad16[0x22];
    void (*update)(struct SnowProp*);
} SnowProp;

extern void SnowPlaySfx(s32, s32, s32);
extern void SnowPropMoogleHit(SnowProp*);
extern void SnowPropMoogleAlt(SnowProp*);
extern void SnowPropMoogleAnim(SnowProp*);

void SnowPropMoogleIdle(SnowProp* p) {
    if (p->hitFlags != 0) {
        if (p->hitFlags & 2) {
            p->hitRadius = 0;
            SnowPlaySfx(3, 0xF0, 0);
            p->update = SnowPropMoogleHit;
        } else {
            p->update = SnowPropMoogleAlt;
        }
    }
    if (p->frameA - 0xEA == 2) {
        SnowPropMoogleAnim(p);
    }
}
