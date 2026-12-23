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
    s32 targetX;
    s32 pad40;
    s32 timer;
    s32 animFrame;
    u8 pad4C[0x20];
    s32 velX;
    s32 velY;
    s32 velZ;
} SnowProp;

extern u16 g_SnowWalkFrames[];

extern void SnowPropHitSpinFly(SnowProp*);
extern void SnowPropHitAlt(SnowProp*);
extern void SnowPropTurnBack(SnowProp*);

void SnowPropWalkPatrol(SnowProp* p) {
    s32 dx;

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
    if (abs(p->targetX - p->posX) <= 0xFFFF) {
        p->frameB = 0x106;
        p->update = SnowPropTurnBack;
        p->timer = 8;
    }
}
