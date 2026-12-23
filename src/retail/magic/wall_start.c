//! PSYQ=3.3 CC1=2.6.3
#include "wall.h"

// The three strengths of the spell: the stronger, the larger and brighter the barrier.
void MagicStartSmall(s32 targets, s32 caster) {
    g_MagicBarrierScale = 0x1000;
    g_MagicBarrierFade = 0xD00;
    BattleEffectRegister(MagicFlipPage);
    MagicAnimationRegister(targets, caster, 0, MagicSpawnBarrier);
    BattleAkaoCommand(AKAO_PLAY_SOUND, AKAO_PAN_CENTER, 0x44);
}

void MagicStart(s32 targets, s32 caster) {
    g_MagicBarrierScale = 0x1800;
    g_MagicBarrierFade = 0x800;
    BattleEffectRegister(MagicFlipPage);
    MagicAnimationRegister(targets, caster, 0, MagicSpawnBarrier);
    BattleAkaoCommand(AKAO_PLAY_SOUND, AKAO_PAN_CENTER, 0x44);
}

void MagicStartLarge(s32 targets, s32 caster) {
    g_MagicBarrierScale = 0x2000;
    g_MagicBarrierFade = 0;
    BattleEffectRegister(MagicFlipPage);
    MagicAnimationRegister(targets, caster, 0, MagicSpawnBarrier);
}
