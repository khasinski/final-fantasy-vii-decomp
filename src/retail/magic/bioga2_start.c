//! PSYQ=3.3 CC1=2.6.3
#include "biora.h"

extern SVECTOR g_MagicCenter;
extern s32 g_MagicTargets;
extern u8 g_BattleEffectOnlyAction;
extern u_long g_MagicTexture[];
extern u_long g_MagicSplashTexture[];

void MagicUpdateBioga(void);

void MagicStart(s32 targets, s32 caster) {
    if (!g_BattleEffectOnlyAction) {
        BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
        BattleSetLoadTimToVram(g_MagicSplashTexture, 0, 0, 0);
    }
    BattleEffectRegister(MagicFlipPage);
    g_MagicTargets = targets;
    BattleEntityGetCenter(targets, &g_MagicCenter);
    BattleEffectRegister(MagicUpdateBioga);
}
