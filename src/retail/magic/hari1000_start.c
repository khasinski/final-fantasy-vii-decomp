//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

extern u_long g_MagicNeedleTexture[];
extern u_long g_MagicPuffTexture[];
extern u_long g_MagicCactusTexture[];

void MagicSpawnPath(s32 target, s32 caster);

void MagicStart(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicPuffTexture, 0, 0, 0);
    BattleSetLoadTimToVram(g_MagicNeedleTexture, 0, 0, 0);
    BattleSetLoadTimToVram(g_MagicCactusTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 4, MagicSpawnPath);
    BattlePlaySoundAtActor(0x63, caster, 0x40);
}
