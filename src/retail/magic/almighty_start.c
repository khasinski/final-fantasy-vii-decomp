//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

extern s32 g_MagicSparkleCount;
extern s16 g_BattleReflectTargetMask;

s32 BattleCountSetBits(s32 mask);
void MagicSpawnSparkles(s32 target, s32 caster);

void MagicStart(s32 targets, s32 caster) {
    s32 count;

    BattleEffectRegister(MagicFlipPage);
    count = BattleCountSetBits(targets);
    g_MagicSparkleCount = count == 1 ? 6 : 3;
    MagicAnimationRegister(targets, caster, count >= 4 ? 10 : 0, MagicSpawnSparkles);
    g_BattleReflectTargetMask = 0;
}
