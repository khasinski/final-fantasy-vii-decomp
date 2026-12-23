//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "common.h"

typedef struct SnowProp {
    u8 active;
    u8 hitFlags;
    s16 id;
    s16 frameA;
    s16 frameB;
    u8 pad08[0x18];
    s16 rotY;
    s16 pad22;
    s16 rotZ;
    s16 pad26;
    s32 posX;
    s32 posY;
    s32 posZ;
    s32 groundY;
    u8 pad38[0x34];
    s32 velX;
    s32 velY;
    s32 velZ;
    s32 pad78;
    s32 hitVelX;
    s32 hitVelZ;
} SnowProp;

extern s16 g_SnowTriggerId;
extern s16 g_SnowCurSec;

extern void SnowPlaySfx(s32, s32, s32);

void SnowPropHitSpinFly(SnowProp* p) {
    if (p->hitFlags & 2) {
        p->hitFlags = 0;
        p->velY = -0x20000;
        p->velX = p->hitVelX;
        p->velZ = p->hitVelZ;
        SnowPlaySfx(3, 0x135, 0);
        p->frameA = 0x105;
        p->frameB = 0x10B;
        g_SnowTriggerId = p->id;
    }
    p->posY += p->velY;
    if (p->posY > p->groundY) {
        p->active = 0;
    } else {
        p->velY += 0x1000;
        p->posX += p->velX;
        p->posZ += p->velZ;
        p->rotZ = 0;
        p->rotY += 0x100;
        p->id = g_SnowCurSec;
    }
}
