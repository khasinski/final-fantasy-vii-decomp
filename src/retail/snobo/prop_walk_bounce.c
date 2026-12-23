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
    u8 pad16[0x12];
    s32 posX;
    s32 posY;
    s32 posZ;
    s32 groundY;
    void (*update)(struct SnowProp*);
    s32 targets[2];
    s32 timer;
    s32 animFrame;
    u8 pad4C[0x20];
    s32 velX;
    s32 velY;
    s32 velZ;
    s32 dir;
} SnowProp;

extern u16 g_SnowWalkFrames[];

extern void SnowPropHitSpinFly(SnowProp*);
extern void SnowPropHitAlt(SnowProp*);
extern void SnowPropWalkTurnDir(SnowProp*);

void SnowPropWalkBounce(SnowProp* p) {
    if (p->hitFlags != 0) {
        if (p->hitFlags & 2) {
            p->hitRadius = 0;
            p->update = SnowPropHitSpinFly;
        } else {
            p->update = SnowPropHitAlt;
        }
    }
    p->posX += p->velX;
    p->posZ += p->velZ;
    p->frameB = g_SnowWalkFrames[(p->animFrame++ >> 1) % 6];
    if (abs(p->targets[p->dir] - p->posX) <= 0x7FFF) {
        p->dir ^= 1;
        p->timer = 0x10;
        p->update = SnowPropWalkTurnDir;
        p->velX = -p->velX;
        p->velZ = -p->velZ;
    }
}
