//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "common.h"

typedef struct SnowProp {
    u8 active;
    u8 hitFlags;
    s16 id;
    s16 frameA;
    s16 frameB;
    u8 pad08[0x20];
    s32 posX;
    s32 posY;
    s32 posZ;
    s32 groundY;
    void (*update)(struct SnowProp*);
    s32 pointType;
    u8 pad40[0x44];
    s16 timer;
} SnowProp;

extern s16 g_SnowBalloonCount;
extern u16 g_SnowBalloonPts[];
extern s16 g_SnowTriggerId;

extern void SnowPlaySfx(s32, s32, s32);
extern s32 rsin(s32);
extern void SnowPropBalloonPop(SnowProp*);

void SnowPropBalloonBob(SnowProp* p) {
    if (p->hitFlags != 0) {
        p->active = 0;
        SnowPlaySfx(3, 0xF9, 0);
        g_SnowBalloonCount += g_SnowBalloonPts[p->pointType];
    } else {
        s16 t = p->timer++;
        p->frameA = ((t >> 3) & 3) + 0xF0;
        p->posY += rsin(t << 5) * 2;
        if (abs(g_SnowTriggerId - p->id) < 2) {
            p->update = SnowPropBalloonPop;
        }
    }
}
