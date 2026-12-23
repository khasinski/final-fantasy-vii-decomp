//! PSYQ=3.3 CC1=2.6.3
#include "kien.h"

extern u_long g_MagicTexture[];

void MagicSpawnBlade(s32 target, s32 caster) {
    SVECTOR unused; // the original reserves this space
    MagicBladeEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateBlade)];

    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[8], &effect->pos);
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->velocity);
    effect->target = target;
    effect->caster = caster;
}

void MagicStart(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 4, MagicSpawnBlade);
    BattlePlaySoundAtActor(0x67, caster, 0x40);
}
