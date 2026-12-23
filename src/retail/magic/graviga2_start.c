//! PSYQ=3.3 CC1=2.6.3

#include "graviga2.h"

extern u8 g_BattleEffectOnlyAction;

void MagicUpdateAttack(void);

void MagicStart(s32 targets) {
    if (!g_BattleEffectOnlyAction) {
        BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    }
    BattleEffectRegister(MagicFlipPage);
    g_MagicTargets = targets;
    BattleEntityGetCenter(targets, &g_MagicCenter);
    g_MagicCenter.vy -= 1000;
    BattleEffectRegister(MagicUpdateAttack);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targets), 0x93);
}
