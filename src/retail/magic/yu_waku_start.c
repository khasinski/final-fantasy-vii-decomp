//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

extern u_long g_MagicTexture[];

void MagicFlipPageAndFade(void);
void MagicAnimationRegister(s32 targetMask, s32 caster, s32 delay, void (*callback)(s32, s32));
void MagicSpawnPath(s32 target, s32 caster);

void MagicStart(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPageAndFade);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 4, MagicSpawnPath);
    BattlePlaySoundAtActor(0x7D, caster, 0x40);
    g_BattleStageFarColor.r = 0x40;
    g_BattleStageFarColor.g = 0x20;
    g_BattleStageFarColor.b = 0x60;
    BattleFixedPointRampUpdateInit(0x1000, 10);
}
