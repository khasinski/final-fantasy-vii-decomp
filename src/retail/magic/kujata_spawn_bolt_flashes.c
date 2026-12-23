//! PSYQ=3.3 CC1=2.6.3
#include "kujata.h"

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    s16 pad0C[4];
    s16 scale;
    s16 pad16[5];
} KujataBoltFlashSpawnEffect;

extern KujataBoltFlashSpawnEffect g_BattleEffectSlots[];

void MagicSpawnKujataBoltFlashes(void) {
    KujataBoltFlashSpawnEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    KujataBoltFlashSpawnEffect* child;
    s32 angle;
    s32 radius;

    if (!g_BattlePaused) {
        if ((slot->frame & 1) == 0) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBoltFlash)];
            angle = rand() & 0xFFF;
            radius = rand() % 1000 + 500;
            child->pos.vx = (radius * rsin(angle)) >> 12;
            child->pos.vy = rand() % 1000 - 1000;
            child->pos.vz = (radius * rcos(angle)) >> 12;
            child->scale = rand() % 3584 + 512;
        }
        slot->frame++;
        if (slot->frame >= 30) {
            slot->state = -1;
        }
    }
}
