//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "common.h"

typedef struct SnowProp {
    u8 active;
    u8 hitFlags;
    s16 id;
    u8 pad04[0xC];
    s32 scale;
    s16 hitRadius;
    u8 pad16[0x22];
    void (*update)(struct SnowProp*);
    u8 pad3C[0x30];
    s32 velX;
    s32 velY;
    s32 velZ;
    s32 pad78;
    s32 hitVelX;
    s32 hitVelZ;
    s16 pad84;
    u16 animTimer;
} SnowProp;

extern void SnowPlaySfx(s32, s32, s32);
extern void SnowPropTreeFly(SnowProp*);
extern void SnowPropTreeHitAlt(SnowProp*);

void SnowPropTreeSway(SnowProp* p) {
    s32 phase;

    phase = p->animTimer++ & 0x1F;
    if (phase > 0x10) {
        phase = 0x20 - phase;
    }
    p->scale = phase << 7;
    if (p->hitFlags != 0) {
        if (p->hitFlags & 2) {
            p->hitRadius = 0;
            SnowPlaySfx(3, 0x189, 0);
            p->velY = -0x20000;
            p->update = SnowPropTreeFly;
            p->velX = p->hitVelX >> 1;
            p->velZ = p->hitVelZ >> 1;
        } else {
            p->update = SnowPropTreeHitAlt;
        }
    }
}
