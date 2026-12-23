//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

extern u_long g_MagicTexture[];

void MagicAttachTarget(s32 target, s32 caster);

void MagicStart(s32 targets, s32 caster) {
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicFlipPage);
    MagicAnimationRegister(targets, caster, 0, MagicAttachTarget);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targets), 0x3F);
}
