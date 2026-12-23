//! PSYQ=3.3 CC1=2.6.3
#include "jaki.h"

extern s32 g_MagicTargets;
extern u_long g_MagicTexture[];

s32 BattleCountSetBits(s32 bits);
void MagicAttachTarget(s32 target, s32 caster);
void MagicUpdateStage(void);

// The more targets, the fewer particles each of them gets.
void MagicStart(s32 targets, s32 caster) {
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    g_MagicTargets = targets;
    g_MagicSparkCount = g_MagicStreakCount = 14 / BattleCountSetBits(targets);
    MagicClearParticles();
    BattleEffectRegister(MagicFlipPage);
    MagicAnimationRegister(targets, caster, 0, MagicAttachTarget);
    BattleEffectRegister(MagicUpdateParticles);
    BattleEffectRegister(MagicUpdateStage);
}
