//! PSYQ=3.3 CC1=2.6.3
#include "toboe.h"

void MagicSpawnWaves(s32 target, s32 caster) {
    SVECTOR direction; // unused: left over, MagicAttachTarget in mgbeam_attach.c turns its beam to the target by it
    MagicWaveEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateWaves)];

    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[8], &effect->pos);
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->velocity);
    effect->target = target;
}
