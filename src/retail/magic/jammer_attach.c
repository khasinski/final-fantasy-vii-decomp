//! PSYQ=3.3 CC1=2.6.3

#include "white_fang.h"

void MagicAttachTarget(s32 target, s32 caster) {
    MagicFangEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateFang)];

    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[9], &effect->pos);
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->velocity);
    effect->target = target;
    effect->caster = caster;
    BattlePlaySoundAtActor(0x11E, caster, 0);
}
