//! PSYQ=3.3 CC1=2.6.3
#include "osen.h"

extern u8 g_MagicTexture[];

void MagicUpdateAttack(void);

void MagicStart(s32 targets, s32 caster) {
    MagicShotEffect* effect;

    BattleEffectRegister(MagicFlipPage);
    g_MagicTargets = targets;
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattlePlaySoundAtActor(0xBA, caster, 0);
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateAttack)];
    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[9], &effect->pos);
    BattleEntityGetCenter(targets, &effect->velocity);
}
