//! PSYQ=3.3 CC1=2.6.3
#include "night.h"

void MagicBeginAnimation(void) {
    MagicNightEffect* effect;
    MagicNightEffect* slots;
    s32 radius;

    g_BattleEffectSlots[g_BattleEffectCursor].startFrame = EFFECT_DONE;
    slots = g_BattleEffectSlots;
    effect = &slots[BattleEffectRegister(MagicUpdateAttack)];
    BattleGetPartPosition(g_MagicFirstTarget, g_BattleModels[g_MagicFirstTarget].boneIndices[0], &effect->pos);
    radius = g_BattleModels[g_MagicFirstTarget].collisionRadius + 0x1B0;
    if (radius > 0x76C) {
        radius = 0x76C;
    }
    effect->size = radius;
    NIGHT_MODEL->model = g_MagicPillarModel;
    MagicWrapPillar(NIGHT_MODEL);
}
