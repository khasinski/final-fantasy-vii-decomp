//! PSYQ=3.3 CC1=2.6.3
#include "graviga1.h"

#define PRIM_BUFFER_SIZE 0xF000

extern u8 g_MagicPrims[2][PRIM_BUFFER_SIZE];
extern u_long g_MagicTexture[];

void MagicAttachTarget(s32 target, s32 caster);

void MagicSelectPage(void) {
    MagicGravityEffect* effect = CURRENT_EFFECT;

    g_MagicPrimBuffer = g_MagicPrims[effect->frame];
    effect->frame ^= 1;
    if (g_BattleEffectCount < 2) {
        BattleFixedPointRampUpdateInit(0, 4);
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicStart(s32 targetMask, s32 caster) {
    s32 i;

    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicSelectPage);
    for (i = 0; i < STREAK_COUNT; i++) {
        g_MagicStreaks[i].startFrame = EFFECT_DONE;
    }
    MagicAnimationRegister(targetMask, caster, 8, MagicAttachTarget);
}
