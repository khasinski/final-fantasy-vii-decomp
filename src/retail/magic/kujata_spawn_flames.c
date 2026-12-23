//! PSYQ=3.3 CC1=2.6.3
#include "kujata.h"

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    SVECTOR vel;
    s16 pad14[6];
} KujataFlameEffect;

extern KujataFlameEffect g_BattleEffectSlots[];

void MagicSpawnKujataFlames(void) {
    KujataFlameEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    KujataFlameEffect* child;
    s32 angle;

    if (!g_BattlePaused) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateFlame)];
        child->state = 0;
        child->pos.vx = child->pos.vy = child->pos.vz = 0;
        angle = rand() & 0xFFF;
        child->vel.vx = rsin(angle);
        child->vel.vy = 0;
        child->vel.vz = rcos(angle);
        slot->frame++;
        if (slot->frame >= 10) {
            slot->state = -1;
        }
    }
}
