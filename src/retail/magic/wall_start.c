//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

extern s32 g_MagicBarrierScale;
extern s32 g_MagicBarrierFade;

void MagicSpawnBarrier(s32 target, s32 caster);

void MagicStartSmall(s32 targets, s32 caster) {
    g_MagicBarrierScale = 0x1000;
    g_MagicBarrierFade = 0xD00;
    BattleEffectRegister(MagicFlipPage);
    MagicAnimationRegister(targets, caster, 0, MagicSpawnBarrier);
    BattleAkaoCommand(0x20, 0x40, 0x44);
}

void MagicStart(s32 targets, s32 caster) {
    g_MagicBarrierScale = 0x1800;
    g_MagicBarrierFade = 0x800;
    BattleEffectRegister(MagicFlipPage);
    MagicAnimationRegister(targets, caster, 0, MagicSpawnBarrier);
    BattleAkaoCommand(0x20, 0x40, 0x44);
}

void MagicStartLarge(s32 targets, s32 caster) {
    g_MagicBarrierScale = 0x2000;
    g_MagicBarrierFade = 0;
    BattleEffectRegister(MagicFlipPage);
    MagicAnimationRegister(targets, caster, 0, MagicSpawnBarrier);
}
