//! PSYQ=3.3 CC1=2.6.3
#include "h_blow.h"

#define SMOKE_RATE 0x200 // a frame, in 1/256

// Scratchpad work area
typedef struct {
    SVECTOR offset;
    MATRIX matrix;
} MagicThrownWork;

extern ModelRenderDesc g_MagicShadow;
extern MATRIX g_MagicShadowMatrix;
extern MagicThrownWork* g_MagicThrownWork;

void BattleModelDeactivate(u8 actor);

void MagicSpawnSmoke(void) {
    MagicBlowEffect* effect = CURRENT_EFFECT;
    MagicBlowEffect* child;
    s32 angle;
    s32 count;

    if (!g_BattlePaused) {
        for (count = ((effect->frame * SMOKE_RATE) & 0xFF) + SMOKE_RATE; count >= 0x100; count -= 0x100) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSmoke)];
            angle = rand() & 0xFFF;
            child->pos.vx = (rsin(angle) * 100) >> 12;
            child->pos.vy = ((rcos(angle) * 100) >> 12) - 500;
            child->pos.vz = -500;
            child->rotation.vx = rand() % 128 - 0x240;
            child->rotation.vy = 0;
            child->rotation.vz = angle;
            child->scale = 0x2000;
        }
        if (++effect->frame >= 5) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// The dead target turns over about its middle, shrinks and is gone after 20 frames.
void MagicUpdateThrown(void) {
    MagicBlowEffect* effect = CURRENT_EFFECT;

    if (!g_BattlePaused) {
        if (++effect->frame >= 20) {
            g_BattleModels[g_MagicTarget].scale = effect->scale;
            g_BattleModels[g_MagicTarget].rootTrans = g_MagicTargetRoot;
            g_BattleModels[g_MagicTarget].rootRot.vz = 0;
            g_BattleModels[g_MagicTarget].specialFlags = g_MagicTargetFlags;
            BattleModelDeactivate(g_MagicTarget);
            effect->startFrame = EFFECT_DONE;
            return;
        }
        effect->pos.vx += effect->rotation.vx;
        effect->pos.vy += effect->rotation.vy;
        effect->pos.vz += effect->rotation.vz;
        effect->rotation.vy += 30;
        g_BattleModels[g_MagicTarget].rootRot.vz += 0x200;
    }
    g_MagicThrownWork->offset.vx = effect->offset.vx;
    g_MagicThrownWork->offset.vy = effect->offset.vy;
    g_MagicThrownWork->offset.vz = effect->offset.vz;
    RotMatrixYXZ(&g_BattleModels[g_MagicTarget].rootRot, &g_MagicThrownWork->matrix);
    ApplyMatrixSV(&g_MagicThrownWork->matrix, &g_MagicThrownWork->offset, &g_MagicThrownWork->offset);
    g_BattleModels[g_MagicTarget].rootTrans.vx =
        effect->pos.vx - g_MagicThrownWork->offset.vx + effect->offset.vx;
    g_BattleModels[g_MagicTarget].rootTrans.vy =
        effect->pos.vy - g_MagicThrownWork->offset.vy + effect->offset.vy;
    g_BattleModels[g_MagicTarget].rootTrans.vz =
        effect->pos.vz - g_MagicThrownWork->offset.vz + effect->offset.vz;
    g_BattleModels[g_MagicTarget].scale = effect->scale + -effect->scale * effect->frame / 20;
    g_MagicShadowMatrix.m[0][0] =
        (g_BattleModels[g_MagicTarget].shadowScaleX * g_BattleModels[g_MagicTarget].scale) >> 12;
    g_MagicShadowMatrix.m[2][2] =
        (g_BattleModels[g_MagicTarget].shadowScaleZ * g_BattleModels[g_MagicTarget].scale) >> 12;
    g_MagicShadowMatrix.t[0] = effect->pos.vx;
    g_MagicShadowMatrix.t[1] = 0;
    g_MagicShadowMatrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &g_MagicShadowMatrix, &g_MagicThrownWork->matrix);
    SetRotMatrix(&g_MagicThrownWork->matrix);
    SetTransMatrix(&g_MagicThrownWork->matrix);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicShadow, g_cDb->otShadow, 0, g_MagicPrimBuffer);
}
