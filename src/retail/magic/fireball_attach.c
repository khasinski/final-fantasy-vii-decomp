//! PSYQ=3.3 CC1=2.6.3

#include "fireball.h"

void MagicAttachTarget(s32 target, s32 caster) {
    MagicFireballEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdatePath)];

    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[8], &effect->pos);
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->velocity);
    effect->target = target;
    BattlePlaySoundAtActor(0x163, caster, 0);
}
