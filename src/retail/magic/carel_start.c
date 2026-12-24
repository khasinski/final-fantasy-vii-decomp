//! PSYQ=3.3 CC1=2.6.3
#include "carel.h"

// Frames between two targets: a large group is not hit at once.
#define GROUP_DELAY(targets) (BattleCountSetBits(targets) >= 5 ? 10 : 0)

// The entry of one effect. All of them put sparks on each target and play a sound.
#define START_SPARKS(name, attach, delay, sound)                                                                       \
    void name(s32 targets, s32 caster) {                                                                               \
        BattleEffectRegister(MagicFlipPage);                                                                           \
        MagicAnimationRegister(targets, caster, delay, attach);                                                        \
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targets), sound);                                  \
    }

// Cure, Potion
void MagicAttach0(s32 target) {
    MagicSparkleEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSparkles)];

    effect->clut = SPARK_CLUT(0);
    effect->target = target;
    effect->row = effect->part = 0;
    effect->tpage = SPARK_TPAGE;
}

START_SPARKS(MagicStart0, MagicAttach0, GROUP_DELAY(targets), SFX_CURE)

// Cura, X-Potion
void MagicAttach1(s32 target) {
    MagicSparkleEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSparkles)];

    effect->row = 0x40;
    effect->clut = SPARK_CLUT(5);
    effect->target = target;
    effect->part = 0;
    effect->tpage = SPARK_TPAGE;
}

START_SPARKS(MagicStart1, MagicAttach1, GROUP_DELAY(targets), SFX_CURA)

// Curaga, Elixir
void MagicAttach2(s32 target) {
    MagicSparkleEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateMixedSparkles)];

    effect->target = target;
    effect->part = 0;
    effect->tpage = SPARK_TPAGE;
}

START_SPARKS(MagicStart2, MagicAttach2, GROUP_DELAY(targets), SFX_CURAGA)

// Poisona, Antidote
void MagicAttach3(s32 target) {
    MagicSparkleEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateTwoSparkles)];

    effect->target = target;
    effect->part = 0;
    effect->tpage = SPARK_TPAGE;
}

START_SPARKS(MagicStart3, MagicAttach3, GROUP_DELAY(targets), SFX_POISONA)

// Regen
void MagicAttach4(s32 target) {
    MagicSparkleEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSparkles)];

    effect->row = 0x60;
    effect->clut = SPARK_CLUT(2);
    effect->target = target;
    effect->part = 0;
    effect->tpage = SPARK_TPAGE;
}

START_SPARKS(MagicStart4, MagicAttach4, GROUP_DELAY(targets), SFX_REGEN)

// Ether
void MagicAttach5(s32 target) {
    MagicSparkleEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSparkles)];

    effect->clut = SPARK_CLUT(9);
    effect->target = target;
    effect->row = effect->part = 0;
    effect->tpage = SPARK_TPAGE;
}

START_SPARKS(MagicStart5, MagicAttach5, GROUP_DELAY(targets), SFX_ETHER)

// Turbo Ether
void MagicAttach6(s32 target) {
    MagicSparkleEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSparkles)];

    effect->row = 0x20;
    effect->clut = SPARK_CLUT(4);
    effect->target = target;
    effect->part = 0;
    effect->tpage = SPARK_TPAGE;
}

START_SPARKS(MagicStart6, MagicAttach6, GROUP_DELAY(targets), SFX_ETHER)

// Phoenix Down
void MagicAttach7(s32 target) {
    MagicSparkleEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSparkles)];

    effect->row = 0x20;
    effect->clut = SPARK_CLUT(3);
    effect->target = target;
    effect->part = 0;
    effect->tpage = SPARK_TPAGE;
}

START_SPARKS(MagicStart7, MagicAttach7, GROUP_DELAY(targets), 0x17E)

// an enemy attack
void MagicAttach8(s32 target) {
    MagicSparkleEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSparkles)];

    effect->clut = SPARK_CLUT(8);
    effect->target = target;
    effect->row = effect->part = 0;
    effect->tpage = SPARK_TPAGE;
}

START_SPARKS(MagicStart8, MagicAttach8, 0, 0x166)

// Hi-Potion
void MagicAttach9(s32 target) {
    MagicSparkleEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSparkles)];

    effect->row = 0x20;
    effect->clut = SPARK_CLUT(1);
    effect->target = target;
    effect->part = 0;
    effect->tpage = SPARK_TPAGE;
}

START_SPARKS(MagicStart9, MagicAttach9, GROUP_DELAY(targets), SFX_HI_POTION)
