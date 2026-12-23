//! PSYQ=3.3 CC1=2.6.3

#include "breath.h"

extern u_long g_MagicTexture[];

void MagicSpawnPath(s32 target, s32 caster);

void MagicStart(s32 targetMask, s32 caster) {
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targetMask, caster, 4, MagicSpawnPath);
    g_AkaoCmd.opcode = AKAO_PLAY_SLOT2;
    g_AkaoCmd.params[0] = AKAO_PAN_CENTER;
    g_AkaoCmd.params[1] = 0xB2;
    AkaoExec();
    BattleEffectRegister(MagicFlipPage);
}
