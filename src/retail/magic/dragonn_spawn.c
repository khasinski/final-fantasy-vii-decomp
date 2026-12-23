//! PSYQ=3.3 CC1=2.6.3
#include "dragonn.h"

// The task spawns both and is done.
void MagicSpawnRings(void) {
    MagicDragonEffect* rings;
    MagicDragonEffect* disc;

    rings = CURRENT_EFFECT;
    rings->startFrame = EFFECT_DONE;
    rings = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateRings)];
    BattleGetPartPosition(g_MagicTarget, g_BattleModels[g_MagicTarget].boneIndices[0], &rings->pos);
    rings->size = 0x1000;
    rings->angle = 0;
    rings->scale = 0;
    rings->ring = 0;
    rings->spin = -0x120;
    rings->growth = 0x155;
    rings->fade = rings->size / 12;
    disc = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDisc)];
    disc->pos = rings->pos;
    disc->size = 0x1333;
    disc->angle = 0;
    disc->scale = 0;
    disc->spin = 0x20;
    disc->growth = 0x199;
    disc->fade = disc->size / 12;
}
