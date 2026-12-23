//! PSYQ=3.3 CC1=2.6.3

#include "effect.h"

extern u_long g_MagicTexture[];

void MagicAttachTarget(s32 target, s32 caster);

void MagicStart(s32 targetMask, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targetMask, caster, 4, MagicAttachTarget);
    g_AkaoCmd.opcode = AKAO_PLAY_SLOT2;
    g_AkaoCmd.params[0] = AKAO_PAN_CENTER;
    g_AkaoCmd.params[1] = 0x173;
    AkaoExec();
}
