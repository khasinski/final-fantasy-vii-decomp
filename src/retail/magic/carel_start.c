//! PSYQ=3.3 CC1=2.6.3
#include "carel.h"

void MagicAttach0(s32 target) {
    MagicSparkEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSparks)];

    effect->clut = SPARK_CLUT(0);
    effect->target = target;
    effect->v = effect->bone = 0;
    effect->tpage = SPARK_TPAGE;
}

void MagicStart0(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    MagicAnimationRegister(targets, caster, BattleCountSetBits(targets) >= 5 ? 10 : 0, MagicAttach0);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targets), 0x6);
}

void MagicAttach1(s32 target) {
    MagicSparkEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSparks)];

    effect->v = 0x40;
    effect->clut = SPARK_CLUT(5);
    effect->target = target;
    effect->bone = 0;
    effect->tpage = SPARK_TPAGE;
}

void MagicStart1(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    MagicAnimationRegister(targets, caster, BattleCountSetBits(targets) >= 5 ? 10 : 0, MagicAttach1);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targets), 0x8);
}

void MagicAttach2(s32 target) {
    MagicSparkEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateMixedSparks)];

    effect->target = target;
    effect->bone = 0;
    effect->tpage = SPARK_TPAGE;
}

void MagicStart2(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    MagicAnimationRegister(targets, caster, BattleCountSetBits(targets) >= 5 ? 10 : 0, MagicAttach2);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targets), 0x45);
}

void MagicAttach3(s32 target) {
    MagicSparkEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateTwoSparks)];

    effect->target = target;
    effect->bone = 0;
    effect->tpage = SPARK_TPAGE;
}

void MagicStart3(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    MagicAnimationRegister(targets, caster, BattleCountSetBits(targets) >= 5 ? 10 : 0, MagicAttach3);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targets), 0x5C);
}

void MagicAttach4(s32 target) {
    MagicSparkEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSparks)];

    effect->v = 0x60;
    effect->clut = SPARK_CLUT(2);
    effect->target = target;
    effect->bone = 0;
    effect->tpage = SPARK_TPAGE;
}

void MagicStart4(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    MagicAnimationRegister(targets, caster, BattleCountSetBits(targets) >= 5 ? 10 : 0, MagicAttach4);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targets), 0x5B);
}

void MagicAttach5(s32 target) {
    MagicSparkEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSparks)];

    effect->clut = SPARK_CLUT(9);
    effect->target = target;
    effect->v = effect->bone = 0;
    effect->tpage = SPARK_TPAGE;
}

void MagicStart5(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    MagicAnimationRegister(targets, caster, BattleCountSetBits(targets) >= 5 ? 10 : 0, MagicAttach5);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targets), 0x1F);
}

void MagicAttach6(s32 target) {
    MagicSparkEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSparks)];

    effect->v = 0x20;
    effect->clut = SPARK_CLUT(4);
    effect->target = target;
    effect->bone = 0;
    effect->tpage = SPARK_TPAGE;
}

void MagicStart6(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    MagicAnimationRegister(targets, caster, BattleCountSetBits(targets) >= 5 ? 10 : 0, MagicAttach6);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targets), 0x1F);
}

void MagicAttach7(s32 target) {
    MagicSparkEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSparks)];

    effect->v = 0x20;
    effect->clut = SPARK_CLUT(3);
    effect->target = target;
    effect->bone = 0;
    effect->tpage = SPARK_TPAGE;
}

void MagicStart7(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    MagicAnimationRegister(targets, caster, BattleCountSetBits(targets) >= 5 ? 10 : 0, MagicAttach7);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targets), 0x17E);
}

void MagicAttach8(s32 target) {
    MagicSparkEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSparks)];

    effect->clut = SPARK_CLUT(8);
    effect->target = target;
    effect->v = effect->bone = 0;
    effect->tpage = SPARK_TPAGE;
}

void MagicStart8(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    MagicAnimationRegister(targets, caster, 0, MagicAttach8);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targets), 0x166);
}

void MagicAttach9(s32 target) {
    MagicSparkEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSparks)];

    effect->v = 0x20;
    effect->clut = SPARK_CLUT(1);
    effect->target = target;
    effect->bone = 0;
    effect->tpage = SPARK_TPAGE;
}

void MagicStart9(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    MagicAnimationRegister(targets, caster, BattleCountSetBits(targets) >= 5 ? 10 : 0, MagicAttach9);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targets), 0x7);
}
