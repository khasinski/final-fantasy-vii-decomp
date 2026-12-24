//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

void MagicSpawnPath(s32 target, s32 caster);

// launch.c with a sound.
void MagicStart(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 4, MagicSpawnPath);
    BattlePlaySoundAtActor(0x83, caster, AKAO_PAN_CENTER);
}
