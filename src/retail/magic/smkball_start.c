//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

extern u_long g_MagicTexture[];

void MagicUpdateSmoke(void);

void MagicStart(s32 targets, s32 caster) {
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicFlipPage);
    BattleEffectRegister(MagicUpdateSmoke);
    BattleAkaoCommand(0x20, 0x40, 0x261);
}
