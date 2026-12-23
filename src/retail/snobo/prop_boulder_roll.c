//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "common.h"

typedef struct SnowProp {
    u8 active;
    u8 hitFlags;
    s16 id;
    u8 pad04[0x10];
    s16 hitRadius;
    u8 pad16[0x8];
    s16 rotX;
    s16 rotY;
    s16 pad22;
    s16 rotZ;
    s16 pad26;
    s32 posX;
    s32 posY;
    s32 posZ;
    s32 groundY;
    void (*update)(struct SnowProp*);
    u8 pad3C[0xC];
    s32 param;
    u8 pad4C[0x20];
    s32 velX;
    s32 velY;
    s32 velZ;
    u8 pad78[0xC];
    s16 timer;
    s16 wasHit;
    s16 pad88;
    s16 fadeTimer;
} SnowProp;

extern u16 g_SnowBoulderSpin[];

extern void SnowPlaySfx(s32, s32, s32);
extern void SnowPropBoulderWait(SnowProp*);
extern s32 rand(void);

void SnowPropBoulderRoll(SnowProp* p) {
    s16 t;

    if (p->hitFlags != 0) {
        p->hitFlags = 0;
        p->hitRadius = 0;
        p->wasHit = 1;
        SnowPlaySfx(2, 0xF0, 0);
    }
    t = p->timer--;
    if (t == 0) {
        if (p->wasHit != 0) {
            p->active = 0;
        } else {
            p->hitFlags = 0;
            p->update = SnowPropBoulderWait;
            p->timer = (rand() & 0x1F) + 8;
        }
    } else if (t < 0x10) {
        p->fadeTimer++;
    }
    p->posX += p->velX;
    p->posY += p->velY;
    p->posZ += p->velZ;
    p->rotX += g_SnowBoulderSpin[p->param];
    p->rotZ = 0;
}
