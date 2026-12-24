//! PSYQ=3.3 CC1=2.6.3
#include "seed.h"

extern u_long g_MagicSmallSeedTexture[];
extern u_long g_MagicSeedTexture[];
extern u_long g_MagicPuffTexture[];

void MagicStart(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicSmallSeedTexture, 0, 0, 0);
    BattleSetLoadTimToVram(g_MagicSeedTexture, 0, 0, 0);
    BattleSetLoadTimToVram(g_MagicPuffTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 4, MagicSpawnPath);
    BattlePlaySoundAtActor(0x64, caster, AKAO_PAN_CENTER);
}
