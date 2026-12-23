//! PSYQ=3.3 CC1=2.6.3
#include "climb.h"

#define SCREEN_FLASH_FRAME 36 // the whole screen turns white
#define FLASH_FRAME 37
#define TRAIL_FRAME 56
#define SWING_SOUND_FRAME 59
#define HIT_FRAME 79

// Scratchpad work area
typedef struct {
    SVECTOR pos;
    MATRIX matrix;
} MagicFlashWork;

extern SpriteRenderDesc g_MagicFlash;
extern SpriteAnim g_MagicFlashFrames;
extern MagicFlashWork* g_MagicFlashWork;

// A gleam on the blade before the swing.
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

// The blade gleams, leaves a trail while it swings, and all targets are hit after it.
void MagicUpdateAttack(void) {
    MagicClimbEffect* effect = CURRENT_EFFECT;
    MagicClimbEffect* child;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == SCREEN_FLASH_FRAME) {
        BattleFixedPointRampInit(1);
    }
    if (effect->frame == FLASH_FRAME) {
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
    if (effect->frame == TRAIL_FRAME) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateTrail)];
        child->startFrame = 0;
    }
    if (effect->frame == SWING_SOUND_FRAME) {
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&g_BattleModels[g_MagicCaster].rootTrans), 0x1B);
    }
    if (effect->frame == HIT_FRAME) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((g_MagicTargets >> i) & 1) {
                BattleQueueTargetImpact(i);
            }
        }
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}
