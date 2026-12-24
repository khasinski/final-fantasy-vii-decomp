//! PSYQ=3.3 CC1=2.6.3
#include "jaki.h"

#define MAX_PARTICLES 14 // of each kind in a frame

extern u8 g_MagicPages[2][0x10000];
extern s32 g_MagicTargets;
extern u_long g_MagicTexture[];

s32 BattleCountSetBits(s32 bits);
void MagicAttachTarget(s32 target, s32 caster);

// The light goes out twice, for a moment.
void MagicUpdateStage(void) {
    MagicJakiEffect* effect = CURRENT_EFFECT;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(g_MagicTargets), 0x241);
    }
    if (effect->frame == 25) {
        BattleFixedPointRampInit(1);
        BattleAkaoCommand(AKAO_PLAY_SOUND, AKAO_PAN_CENTER, 0x189);
    } else if (effect->frame == 26) {
        BattleFixedPointRampReconfigure(5);
    } else if (effect->frame == 30) {
        BattleFixedPointRampInit(1);
        BattleAkaoCommand(AKAO_PLAY_SOUND, AKAO_PAN_CENTER, 0x189);
    } else if (effect->frame == 31) {
        BattleFixedPointRampReconfigure(10);
    }
    if (effect->frame == ATTACK_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicFlipPage(void) {
    MagicJakiEffect* effect = CURRENT_EFFECT;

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
    g_MagicSparkCount = g_MagicStreakCount = MAX_PARTICLES / BattleCountSetBits(targets);
    MagicClearParticles();
    BattleEffectRegister(MagicFlipPage);
    MagicAnimationRegister(targets, caster, 0, MagicAttachTarget);
    BattleEffectRegister(MagicUpdateParticles);
    BattleEffectRegister(MagicUpdateStage);
}
