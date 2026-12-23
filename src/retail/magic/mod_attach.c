//! PSYQ=3.3 CC1=2.6.3

#include "mod.h"

void MagicAttachTarget(s32 target, s32 caster) {
    SVECTOR* pos;
    SVECTOR* first;
    MagicSerpentEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateAttack)];

    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[0], &effect->pos);
    first = &g_BattleModels->rootTrans;
    pos = (SVECTOR*)((u8*)first + target * sizeof(BattleModel));
    effect->velocity.vx = pos->vx;
    effect->velocity.vy = pos->vy;
    effect->velocity.vz = pos->vz;
    effect->caster = caster;
    effect->target = target;
    effect->step = 300;
}
