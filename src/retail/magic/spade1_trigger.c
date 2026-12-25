//! PSYQ=3.3 CC1=2.6.3
#include "card.h"

// Shows the icon and the sound of the card, then the damage.
void MagicCardTrigger(void) {
    MagicCardEffect* effect = CURRENT_EFFECT;

    if (!g_BattlePaused) {
        if (effect->frame == CARD_RESOLVE_FRAME) {
            if (g_MagicCardOrigin.pad >= 0x400 && g_MagicCardOrigin.pad < 0xC00) {
                BattleSpawnKeyframeEffectOnUnit(g_MagicFirstTarget, 0x115);
            } else {
                BattleSpawnKeyframeEffectOnUnit(g_MagicFirstTarget, 0x15);
            }
            BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&effect->pos), 0xE3);
        }
        if (effect->frame == 91) {
            BattleQueueTargetImpact(g_MagicFirstTarget);
        }
        if (effect->frame >= 96) {
            effect->startFrame = EFFECT_DONE;
        }
        effect->frame++;
    }
}
