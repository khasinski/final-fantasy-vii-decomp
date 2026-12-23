//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

extern s32 g_MagicTargets;
extern u_long g_MagicTexture[];

void MagicClearParticles(void);
void MagicDrawParticles(void);
void MagicUpdateSound(void);
void MagicAttachTarget(s32 target, s32 caster);

void MagicStart(s32 targets, s32 caster) {
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicFlipPage);
    MagicClearParticles();
    BattleEffectRegister(MagicDrawParticles);
    g_MagicTargets = targets;
    MagicAnimationRegister(targets, caster, 0, MagicAttachTarget);
    BattleEffectRegister(MagicUpdateSound);
}
