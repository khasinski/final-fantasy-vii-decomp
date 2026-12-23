//! PSYQ=3.3 CC1=2.6.3
#include "kujata.h"

typedef struct {
    s16 count;
    s16 frame;
    SVECTOR pos;
    SVECTOR vel;
    s16 pad14;
    s16 life;
    s16 pad18[4];
} KujataMeteorEffect;

extern KujataMeteorEffect g_BattleEffectSlots[];

void MagicSpawnKujataMeteors(void) {
    KujataMeteorEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    KujataMeteorEffect* child;
    s32 i;
    s32 radius;

    if (!g_BattlePaused) {
        for (i = 0; i < 2; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateMeteor)];
            child->pos.vx = child->pos.vz = 0;
            child->pos.vy = -10000;
            g_MagicMeteorAngle += (rand() & 0x3FF) + 0x200;
            radius = rand() % 700 + 100;
            child->vel.vx = (radius * rsin(g_MagicMeteorAngle)) >> 12;
            child->vel.vy = 1000;
            child->vel.vz = (radius * rcos(g_MagicMeteorAngle)) >> 12;
            child->life = 10;
            slot->count--;
            if (slot->count == 0) {
                slot->count = -1;
                return;
            }
        }
        slot->frame++;
    }
}
