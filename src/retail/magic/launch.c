//! PSYQ=3.3 CC1=2.6.3

#include "effect.h"

#ifndef MAGIC_FRAME_STEP
#define MAGIC_FRAME_STEP 4 // frames from one target to the next
#endif

void MagicAttachTarget(s32 target, s32 caster);

// Starts an attack on each target in turn.
void MagicStart(s32 targetMask, s32 caster) {
#ifdef MAGIC_LOAD_FIRST
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicFlipPage);
#else
    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
#endif
    MagicAnimationRegister(targetMask, caster, MAGIC_FRAME_STEP, MagicAttachTarget);
}
