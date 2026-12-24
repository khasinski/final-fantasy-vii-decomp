//! PSYQ=3.3 CC1=2.6.3
#include "white_fang.h"

// One attack for each target
void MagicAttachTarget(s32 target, s32 caster) {
    MagicFangEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateFang)];

    BattleGetPartPosition(caster, FIRST_BONE(caster), &effect->pos);
    BattleGetPartPosition(target, FIRST_BONE(target), &effect->velocity);
    effect->target = target;
    effect->caster = caster;
    BattlePlaySoundAtActor(0x14, caster, 0);
}
