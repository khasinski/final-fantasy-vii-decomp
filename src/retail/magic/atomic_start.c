//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

extern u_long g_MagicTexture[];

void MagicSpawnPath(void);

void MagicStart(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 4, MagicSpawnPath);
    BattlePlaySoundAtActor(0xCF, caster, 0);
}
