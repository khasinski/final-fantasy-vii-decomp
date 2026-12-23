//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

extern s32 g_MagicSparkleCount;
extern s32 g_MagicTargetCount;
extern u_long g_MagicTexture[];

s32 BattleCountSetBits(s32 mask);
void MagicSpawnSparkles(s32 target, s32 caster);

void MagicStart(s32 targets, s32 caster) {
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicFlipPage);
    g_MagicTargetCount = BattleCountSetBits(targets);
    g_MagicSparkleCount = g_MagicTargetCount == 1 ? 6 : 3;
    MagicAnimationRegister(targets, caster, g_MagicTargetCount >= 4 ? 10 : 0, MagicSpawnSparkles);
    if (g_MagicTargetCount < 4) {
        BattleAkaoCommand(0x20, BattleEntityGetStereoPan(targets), 0x8B);
    }
}
