//! PSYQ=3.3 CC1=2.6.3

#include "effect.h"
#include "launch.h"

void MagicStart(s32 targetMask, s32 caster) {
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicFlipPage);
    MagicAnimationRegister(targetMask, caster, 4, MagicAttachTarget);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&g_BattleModels[caster].rootTrans), 0x31);
}
