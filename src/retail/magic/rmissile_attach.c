//! PSYQ=3.3 CC1=2.6.3

#include "drain.h"

void MagicUpdateDrain(void);

void MagicAttachTarget(s32 target, s32 caster) {
    MagicDrainEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateDrain)];

    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[9], &effect->pos);
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->velocity);
    effect->target = target;
    effect->caster = caster;
}
