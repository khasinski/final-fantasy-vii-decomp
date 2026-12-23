//! PSYQ=3.3 CC1=2.6.3
#include "night.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

void MagicBeginAnimation(void) {
    MagicNightEffect* effect;
    s32 radius;

    CURRENT_EFFECT->startFrame = EFFECT_DONE;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateNight)];
    BattleGetPartPosition(g_MagicFirstTarget, g_BattleModels[g_MagicFirstTarget].boneIndices[0], &effect->pos);
    radius = g_BattleModels[g_MagicFirstTarget].collisionRadius + 0x1B0;
    if (radius > 0x76C) {
        radius = 0x76C;
    }
    effect->size = radius;
    NIGHT_MODEL->model = g_MagicPillarModel;
    MagicWrapPillar(NIGHT_MODEL);
}
