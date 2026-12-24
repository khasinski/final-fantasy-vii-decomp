//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

void MagicAttachTarget(s32 target, s32 caster);

void MagicStart(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 4, MagicAttachTarget);
    BattlePlaySoundAtActor(0x119, caster, 0);
    g_BattleStageTint.color.r = g_BattleStageTint.color.g = g_BattleStageTint.color.b = 0;
    BattleFixedPointRampUpdateInit(0xC00, 10);
}
