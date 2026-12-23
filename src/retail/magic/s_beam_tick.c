//! PSYQ=3.3 CC1=2.6.3
#include "s_beam.h"

extern EffectSlot g_BattleEffectSlots[];

void MagicUpdateSBeam(void) {
    EffectSlot* effect = CURRENT_EFFECT;
    EffectSlot* child;

    if (!g_BattlePaused) {
        if (effect->frame == 18) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateBeamHits)];
            child->startFrame = 0;
            BattleAkaoCommand(AKAO_PLAY_SOUND, AKAO_PAN_CENTER, 0x246);
        }
        if (effect->frame == 90) {
            MagicAnimationRegister(0x3F0, 0, 5, MagicSpawnTargetBeam);
            BattleEffectRegister(MagicSpawnSubBeams);
            effect->startFrame = EFFECT_DONE;
        }
        effect->frame++;
    }
}
