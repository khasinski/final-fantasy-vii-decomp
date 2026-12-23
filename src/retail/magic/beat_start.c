//! PSYQ=3.3 CC1=2.6.3
#include "beat.h"

extern u_long g_MagicTexture[];

void MagicStart(s32 targets, s32 caster) {
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicFlipPage);
    MagicAnimationRegister(targets, caster, 0, MagicSpawnLight);
    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[0],
                          &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSounds)].pos);
}
