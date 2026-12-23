//! PSYQ=3.3 CC1=2.6.3
#include "tupon.h"

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    SVECTOR vel;
    s16 pad14[2];
    s16 scale;
    s16 pad1A[3];
} TuponRockEffect;

extern TuponRockEffect g_BattleEffectSlots[];

void MagicSpawnTuponRocks(void) {
    TuponRockEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    TuponRockEffect* child;
    s32 i;
    s32 angle;
    s32 radius;

    if (!g_BattlePaused) {
        for (i = 0; i < 2; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateTuponRock)];
            child->pos = g_MagicOriginPos;
            angle = rand() & 0xFFF;
            radius = rand() % 2000;
            child->vel.vx = ((radius * rsin(angle)) >> 12) - g_MagicOriginPos.vx;
            child->vel.vy = -g_MagicOriginPos.vy;
            child->vel.vz = ((radius * rcos(angle)) >> 12) - (g_MagicOriginPos.vz - 7000);
            child->scale = rand() % 0x1000 + 0x2000;
        }
        slot->frame++;
        if (slot->frame >= 40) {
            slot->state = -1;
        }
    }
}
