//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "common.h"

typedef struct SnowProp {
    u8 active;
    u8 hitFlags;
    s16 id;
    u8 pad04[0xC];
    s32 scale;
    u8 pad14[0xA];
    s16 rotX;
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
    u8 pad78[0xE];
    u16 animTimer;
    s16 pad88;
    s16 fadeTimer;
} SnowProp;

void SnowPropTreeFly(SnowProp* p) {
    s32 phase;

    phase = p->animTimer++ & 0x1F;
    if (phase > 0x10) {
        phase = 0x20 - phase;
    }
    p->scale = phase << 7;
    p->posY += p->velY;
    if (p->posY > p->groundY) {
        p->active = 0;
    } else {
        p->rotZ = 0;
        p->velY += 0x1000;
        p->posX += p->velX;
        p->posZ += p->velZ;
        p->rotX += 0x20;
        if (p->velY > 0x8000) {
            p->fadeTimer++;
        }
    }
}
