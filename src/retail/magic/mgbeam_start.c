//! PSYQ=3.3 CC1=2.6.3
#include "mgbeam.h"

extern u_long g_MagicRingTexture[];
extern u_long g_MagicTexture[];

void MagicStart(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleSetLoadTimToVram(g_MagicRingTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 4, MagicAttachTarget);
    BattlePlaySoundAtActor(0x65, caster, 0);
}
