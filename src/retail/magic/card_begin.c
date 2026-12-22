//! PSYQ=3.3 CC1=2.6.3

#include "card.h"

void MagicBeginAnimation(void) {
    SVECTOR pos;
    MagicCardEffect* effect;

    effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    effect->startFrame = EFFECT_DONE;
    BattleGetPartPosition(g_MagicFirstTarget, g_BattleModels[g_MagicFirstTarget].boneIndices[0], &pos);
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicCardSequence)];
    effect->pos = pos;
    MagicCardSetOrigin();
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicCardTrigger)];
    effect->pos = pos;
}
