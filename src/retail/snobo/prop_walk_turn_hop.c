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
    u8 pad16[0xA];
    s16 rotY;
    s16 pad22;
    s16 rotZ;
    s16 pad26;
    s32 posX;
    s32 posY;
    s32 posZ;
    s32 groundY;
    void (*update)(struct SnowProp*);
    s32 pad3C;
    s32 pad40;
    s32 timer;
    s32 animFrame;
    u8 pad4C[0x20];
    s32 velX;
} SnowProp;

extern u16 g_SnowWalkFrames[];

extern void SnowPropHitSpinFly(SnowProp*);
extern void SnowPropHitAlt(SnowProp*);
extern void SnowPropHopStart(SnowProp*);

void SnowPropWalkTurnHop(SnowProp* p) {
    if (p->hitFlags != 0) {
        if (p->hitFlags & 2) {
            p->hitRadius = 0;
            p->update = SnowPropHitSpinFly;
        } else {
            p->update = SnowPropHitAlt;
        }
    }
    p->rotY += (p->velX > 0) ? -0x80 : 0x80;
    p->rotZ = 0;
    p->frameB = g_SnowWalkFrames[(p->animFrame++ >> 1) % 6];
    if (--p->timer == 0) {
        p->update = SnowPropHopStart;
        p->animFrame = 8;
        p->timer = p->posY;
    }
}
