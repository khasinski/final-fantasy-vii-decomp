//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    s16 pad4[14];
} MagicJakiTask;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

extern MagicJakiTask g_BattleEffectSlots[];
extern u8 g_MagicPages[2][0x10000];
extern s32 g_MagicSparkCount;
extern s32 g_MagicStreakCount;
extern s32 g_MagicTargets;
extern u_long g_MagicTexture[];

s32 BattleCountSetBits(s32 bits);
void MagicClearParticles(void);
void MagicUpdateParticles(void);
void MagicAttachTarget(s32 target, s32 caster);

// The light goes out twice, for a moment.
void MagicUpdateStage(void) {
    MagicJakiTask* effect = CURRENT_EFFECT;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        BattleAkaoCommand(0x20, BattleEntityGetStereoPan(g_MagicTargets), 0x241);
    }
    if (effect->frame == 25) {
        BattleFixedPointRampInit(1);
        BattleAkaoCommand(0x20, 0x40, 0x189);
    } else if (effect->frame == 26) {
        BattleFixedPointRampReconfigure(5);
    } else if (effect->frame == 30) {
        BattleFixedPointRampInit(1);
        BattleAkaoCommand(0x20, 0x40, 0x189);
    } else if (effect->frame == 31) {
        BattleFixedPointRampReconfigure(10);
    }
    if (effect->frame == 35) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicFlipPage(void) {
    MagicJakiTask* effect = CURRENT_EFFECT;

    g_MagicPrimBuffer = g_MagicPages[effect->frame];
    effect->frame ^= 1;
    if (g_BattleEffectCount < 3) {
        effect->startFrame = EFFECT_DONE;
    }
}

// The more targets, the fewer particles each of them gets.
void MagicStart(s32 targets, s32 caster) {
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    g_MagicTargets = targets;
    g_MagicSparkCount = g_MagicStreakCount = 14 / BattleCountSetBits(targets);
    MagicClearParticles();
    BattleEffectRegister(MagicFlipPage);
    MagicAnimationRegister(targets, caster, 0, MagicAttachTarget);
    BattleEffectRegister(MagicUpdateParticles);
    BattleEffectRegister(MagicUpdateStage);
}
