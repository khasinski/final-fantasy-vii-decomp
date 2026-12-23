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
    u8 pad3C[0x30];
    s32 velX;
    s32 velY;
    s32 velZ;
    s32 pad78;
    s32 hitVelX;
    s32 hitVelZ;
    s16 timer;
} SnowProp;

extern s16 g_SnowTriggerId;

extern void SnowPlaySfx(s32, s32, s32);
extern void SnowPropJumpHit(SnowProp*);
extern void SnowPropJumpAlt(SnowProp*);
extern s32 rand(void);

void SnowPropJumpBob(SnowProp* p) {
    if (p->hitFlags != 0) {
        g_SnowTriggerId = p->id;
        if (p->hitFlags & 2) {
            p->velY = -0x28000;
            p->velX = p->hitVelX;
            p->velZ = p->hitVelZ;
            SnowPlaySfx(3, 0xF0, 0);
            p->hitRadius = 0;
            p->update = SnowPropJumpHit;
        } else {
            p->update = SnowPropJumpAlt;
        }
    } else {
        if (p->timer-- < 0) {
            p->velY = -0x8000;
            p->timer = (rand() & 0x1F) + 0x20;
        }
        p->posY += p->velY;
        p->velY += 0x1000;
        if (p->posY > p->groundY) {
            p->posY = p->groundY;
            p->velY = 0;
        }
    }
}
