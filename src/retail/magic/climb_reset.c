//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

extern s32 g_MagicTargets;
extern s32 g_MagicCaster;
extern u_long g_MagicTexture[];

void MagicUpdateAttack(void);

void MagicStart(s32 targets, s32 caster) {
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    g_MagicTargets = targets;
    g_MagicCaster = caster;
    BattleEffectRegister(MagicFlipPage);
    BattleEffectRegister(MagicUpdateAttack);
}
