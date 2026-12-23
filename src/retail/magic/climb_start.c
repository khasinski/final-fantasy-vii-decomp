//! PSYQ=3.3 CC1=2.6.3
#include "climb.h"

// Scratchpad work area
typedef struct {
    SVECTOR pos;
    MATRIX matrix;
} MagicFlashWork;

extern SpriteRenderDesc g_MagicFlash;
extern SpriteAnim g_MagicFlashFrames;
extern MagicFlashWork* g_MagicFlashWork;

void MagicDrawFlash(void) {
    MagicClimbEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x1800, effect->depthBias);
    g_MagicFlash.frameIndex = effect->frame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicFlash, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame >= (u8)g_MagicFlashFrames.frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicUpdateAttack(void) {
    MagicClimbEffect* effect = CURRENT_EFFECT;
    MagicClimbEffect* child;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 36) {
        BattleFixedPointRampInit(1);
    }
    if (effect->frame == 37) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlash)];
        BattleComputeRelativeMatrix(&g_BattleWorldView.m, &g_BattleWeaponModels[g_MagicCaster].bones[0].m,
                                    &g_MagicFlashWork->matrix);
        g_MagicFlashWork->pos.vx = 0;
        g_MagicFlashWork->pos.vy = 0;
        g_MagicFlashWork->pos.vz = -500;
        ApplyMatrixSV(&g_MagicFlashWork->matrix, &g_MagicFlashWork->pos, &g_MagicFlashWork->pos);
        child->pos.vx = g_MagicFlashWork->pos.vx + g_MagicFlashWork->matrix.t[0];
        child->pos.vy = g_MagicFlashWork->pos.vy + g_MagicFlashWork->matrix.t[1];
        child->pos.vz = g_MagicFlashWork->pos.vz + g_MagicFlashWork->matrix.t[2];
        child->depthBias = -1000;
        BattleFixedPointRampReconfigure(5);
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&child->pos), 0x12);
    }
    if (effect->frame == 56) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateTrail)];
        child->startFrame = 0;
    }
    if (effect->frame == 59) {
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&g_BattleModels[g_MagicCaster].rootTrans), 0x1B);
    }
    if (effect->frame == 79) {
        for (i = 0; i < 10; i++) {
            if ((g_MagicTargets >> i) & 1) {
                BattleQueueTargetImpact(i);
            }
        }
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}
