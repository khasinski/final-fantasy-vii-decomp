//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "common.h"

typedef struct SnowProp {
    u8 active;
    u8 hitFlags;
    s16 id;
    u8 pad04[0x10];
    s16 hitRadius;
    u8 pad16[0x12];
    s32 posX;
    s32 posY;
    s32 posZ;
    s32 groundY;
    void (*update)(struct SnowProp*);
    s32 startX;
    s32 startY;
    s32 startZ;
    s32 param;
    u8 pad4C[0x38];
    s16 timer;
    s16 pad86;
    s16 pad88;
    s16 fadeTimer;
} SnowProp;

extern s16 g_SnowCurSec;
extern u16 g_SnowBoulderDelays[];

extern void SnowPropBoulderRoll(SnowProp*);

void SnowPropBoulderWait(SnowProp* p) {
    if (p->id - g_SnowCurSec < 4) {
        if (--p->timer != -1) {
            p->fadeTimer = -1;
            return;
        }
        p->hitRadius = 0xA0;
        p->posX = p->startX;
        p->posY = p->startY;
        p->posZ = p->startZ;
        p->timer = g_SnowBoulderDelays[p->param >> 1];
        p->fadeTimer = 0;
        p->update = SnowPropBoulderRoll;
    }
}
