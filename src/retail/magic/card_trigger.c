//! PSYQ=3.3 CC1=2.6.3

#include "card.h"

void MagicCardResolve(s32 target, s32 caster);

void MagicCardTrigger(void) {
    MagicCardEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];

    if (!g_BattlePaused) {
        if (effect->frame == 90) {
            MagicCardResolve(g_MagicFirstTarget, g_MagicCaster);
            effect->startFrame = EFFECT_DONE;
        }
        effect->frame++;
    }
}
