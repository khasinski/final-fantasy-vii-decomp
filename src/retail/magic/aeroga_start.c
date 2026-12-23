//! PSYQ=3.3 CC1=2.6.3
#include "aeroga.h"

void MagicSpawnWind(s32 target, s32 caster) {
    MagicWindEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateWind)];

    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->target);
    effect->targetIndex = target;
    BattlePlaySoundAtActor(0xA3, target, AKAO_PAN_CENTER);
}

void MagicStart(s32 targets, s32 caster) {
    s32 i;

    BattleEffectRegister(MagicFlipPage);
    MagicAnimationRegister(targets, caster, 4, MagicSpawnWind);
    for (i = 0; i < STRIP_COUNT; i++) {
        g_MagicStrips[i].active = 0;
    }
}
