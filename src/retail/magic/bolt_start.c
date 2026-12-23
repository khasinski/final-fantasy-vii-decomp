//! PSYQ=3.3 CC1=2.6.3

#include "bolt.h"

extern u_long g_MagicTexture[];

void MagicStart(s32 targetMask, s32 caster) {
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicFlipPage);
    MagicAnimationRegister(targetMask, caster, 0, MagicAttachTarget);
    BattleAkaoCommand(0x20, 0x40, 0x46);
}
