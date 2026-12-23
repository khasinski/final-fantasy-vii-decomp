//! PSYQ=3.3 CC1=2.6.3
#include "yu_waku.h"

void MagicStart(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPageAndFade);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 4, MagicSpawnPath);
    BattlePlaySoundAtActor(0x7D, caster, AKAO_PAN_CENTER);
    g_BattleStageFarColor.r = 0x40;
    g_BattleStageFarColor.g = 0x20;
    g_BattleStageFarColor.b = 0x60;
    BattleFixedPointRampUpdateInit(0x1000, 10);
}
