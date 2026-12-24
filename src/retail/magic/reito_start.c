//! PSYQ=3.3 CC1=2.6.3
#include "reito.h"

#define FLIGHT_FRAMES 8
#ifdef RETAIL_JP
#define ICE_FADE 0xC00
#else
#define ICE_FADE 0xB00
#endif

void MagicStart(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 4, MagicAttachTarget);
    BattlePlaySoundAtActor(0x65, caster, 0);
    MagicSortShards();
    g_BattleStageTint.color.r = g_BattleStageTint.color.g = 0;
    g_BattleStageTint.color.b = 0x40;
    BattleFixedPointRampUpdateInit(ICE_FADE, 10);
}
