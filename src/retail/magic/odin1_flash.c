//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rotation;
    s16 scale;
    s16 width;
    s16 pad18[4];
} MagicOdinEffect;

extern MagicOdinEffect g_BattleEffectSlots[];
extern void* g_BattlePrim;
extern MATRIX g_MagicView;
extern ModelRenderDesc g_MagicSpark;
extern ModelRenderDesc g_MagicPillar;
extern MATRIX g_MagicPillarMatrix;
extern ModelRenderDesc g_MagicGlare;
extern ModelRenderDesc g_MagicSky;
extern MATRIX g_MagicSkyMatrix;
extern MATRIX* g_MagicSkyView;

void* MagicAddSkyPrims(ModelRenderDesc* model, u_long** ot, s32 shift, void* prim);

// Grows, rises and turns; dark at both ends.
void MagicDrawSpark(void) {
    VECTOR* scale = (VECTOR*)0x1F800020;
    MATRIX* matrix = (MATRIX*)0x1F800000;
    MagicOdinEffect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;

    if (frame < 5) {
        g_MagicSpark.color = -(frame << 12) / 5 + 0x1000;
    } else {
        frame -= 5;
        if (frame < 0) {
            g_MagicSpark.color = 0;
        } else if (frame < 5) {
            g_MagicSpark.color = (frame << 12) / 5;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }
    scale->vx = scale->vy = scale->vz = (effect->scale * ((effect->frame << 11) / 10 + 0x1000)) >> 12;
    RotMatrix(&effect->rotation, matrix);
    matrix->t[0] = effect->pos.vx;
    matrix->t[1] = effect->pos.vy;
    matrix->t[2] = effect->pos.vz;
    ScaleMatrix(matrix, scale);
    CompMatrix(&g_MagicView, matrix, matrix);
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicSpark, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
        effect->rotation.vy += 128;
        effect->pos.vy -= 50;
    }
}

void MagicDrawPillar(void) {
    MATRIX* matrix = (MATRIX*)0x1F800000;
    MagicOdinEffect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;
    s32 phase;

    if (frame < 5) {
        g_MagicPillar.color = 0;
    } else {
        frame -= 5;
        if (frame < 10) {
            g_MagicPillar.color = (frame << 12) / 10;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }
    phase = (effect->frame << 12) / 15;
    phase = phase / 4;
    g_MagicPillarMatrix.m[0][0] = g_MagicPillarMatrix.m[1][1] = g_MagicPillarMatrix.m[2][2] =
        rsin(phase) * 3;
    CompMatrix(&g_MagicView, &g_MagicPillarMatrix, matrix);
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
    g_BattlePrim = BattleModelAddPrims(&g_MagicPillar, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicDrawGlare(void) {
    MagicOdinEffect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;
    s32 scale;

    if (frame < 5) {
        g_MagicGlare.color = 0;
        scale = (frame << 14) / 5;
    } else {
        frame -= 5;
        if (frame < 5) {
            g_MagicGlare.color = (frame << 12) / 5;
            scale = 0x4000;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }
    BattleSetBillboardMatrix(&effect->pos, (s16)scale, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicGlare, &g_cDb->otFront[1], 0, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

// The sky comes up over the stage and goes back down.
void MagicDrawSky(void) {
    MagicOdinEffect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;
    s32 ratio;
    s32 scale;

    if (frame < 15) {
        ratio = (frame << 12) / 15;
        scale = (ratio * 0xC00) >> 12;
    } else {
        frame -= 15;
        if (frame < 110) {
            scale = 0xC00;
        } else {
            frame -= 110;
            if (frame < 60) {
                ratio = (frame << 12) / 60;
                scale = ((0x1000 - ratio) * 0xC00) >> 12;
            } else {
                effect->startFrame = EFFECT_DONE;
                return;
            }
        }
    }
    g_MagicSkyMatrix.m[0][0] = g_MagicSkyMatrix.m[1][1] = g_MagicSkyMatrix.m[2][2] = scale;
    CompMatrix(&g_MagicView, &g_MagicSkyMatrix, g_MagicSkyView);
    SetRotMatrix(g_MagicSkyView);
    SetTransMatrix(g_MagicSkyView);
    SetFarColor(0, 0, 0);
    g_BattlePrim = MagicAddSkyPrims(&g_MagicSky, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
