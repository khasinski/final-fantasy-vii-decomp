//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rotation;
    s16 pad14[6];
} MagicOdinEffect;

extern MagicOdinEffect g_BattleEffectSlots[];
extern void* g_BattlePrim;
extern MATRIX g_MagicView;
extern SpriteRenderDesc g_MagicClouds;
extern s32 g_MagicCloudShift;
extern SpriteRenderDesc g_MagicMoon;
extern ModelRenderDesc g_MagicHorizon;
extern MATRIX g_MagicHorizonMatrix;
extern MATRIX* g_MagicHorizonView; // in the scratchpad
extern SpriteRenderDesc g_MagicFog;
extern MATRIX g_MagicFogMatrix;
extern s32 g_MagicFogShift;

MATRIX* MagicSetSpriteMatrix(SVECTOR* pos, s32 scale, s32 depthBias);

// Moves a matrix to a point of the scene, then along the line of sight.
MATRIX* MagicSetViewPosition(SVECTOR* pos, s32 bias, MATRIX* matrix) {
    VECTOR normal;
    long flag;

    SetRotMatrix(&g_MagicView);
    SetTransMatrix(&g_MagicView);
    RotTrans(pos, (VECTOR*)matrix->t, &flag);
    if (bias != 0) {
        VectorNormal((VECTOR*)matrix->t, &normal);
        matrix->t[0] += (bias * normal.vx) >> 12;
        matrix->t[1] += (bias * normal.vy) >> 12;
        matrix->t[2] += (bias * normal.vz) >> 12;
    }
    return matrix;
}

// Three sheets side by side that drift to the left.
void MagicDrawClouds(void) {
    MagicOdinEffect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;
    MATRIX* matrix;

    if (frame < 10) {
        g_MagicClouds.color.r = g_MagicClouds.color.g = g_MagicClouds.color.b = (((frame << 12) / 10) << 7) >> 12;
    } else {
        frame -= 10;
        if (frame < 125) {
            *(u32*)&g_MagicClouds.color = 0x2E808080;
        } else {
            frame -= 125;
            if (frame < 25) {
                if (frame == 0) {
                    effect->pos.vx = 0;
                    effect->pos.vy = -4900;
                    effect->pos.vz = -7692;
                }
            } else {
                effect->startFrame = EFFECT_DONE;
                return;
            }
        }
    }
    matrix = MagicSetSpriteMatrix(&effect->pos, 0x2000, 0);
    matrix->t[0] += g_MagicCloudShift;
    SetTransMatrix(matrix);
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicClouds, &g_cDb->ot[0xFFE], 0, g_BattlePrim);
    matrix->t[0] -= 0x1000;
    SetTransMatrix(matrix);
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicClouds, &g_cDb->ot[0xFFE], 0, g_BattlePrim);
    matrix->t[0] += 0x2000;
    SetTransMatrix(matrix);
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicClouds, &g_cDb->ot[0xFFE], 0, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
        g_MagicCloudShift -= 16;
    }
}

void MagicDrawMoon(void) {
    MagicOdinEffect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;

    if (frame >= 135) {
        frame -= 135;
        if (frame < 25) {
            if (frame == 0) {
                effect->pos.vx = 0;
                effect->pos.vy = -4900;
                effect->pos.vz = -7692;
            }
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }
    MagicSetSpriteMatrix(&effect->pos, 0x2000, 0);
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicMoon, &g_cDb->ot[0xFFF], 0, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicDrawHorizon(void) {
    MagicOdinEffect* effect = CURRENT_EFFECT;

    CompMatrix(&g_MagicView, &g_MagicHorizonMatrix, g_MagicHorizonView);
    SetRotMatrix(g_MagicHorizonView);
    SetTransMatrix(g_MagicHorizonView);
    g_BattlePrim = BattleModelAddPrims(&g_MagicHorizon, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        if (++effect->frame >= 60) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Three sheets again, in front of everything.
void MagicDrawFog(void) {
    MagicOdinEffect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;
    s32 level;

    if (frame < 35) {
        *(u32*)&g_MagicFog.color = 0x2E000000;
    } else {
        frame -= 35;
        if (frame < 10) {
            level = (((frame << 12) / 10) << 6) >> 12;
            g_MagicFog.color.r = level;
            g_MagicFog.color.g = level;
            g_MagicFog.color.b = level;
        } else if ((frame -= 10) < 15) {
            level = 0x40;
            g_MagicFog.color.r = level;
            g_MagicFog.color.g = level;
            g_MagicFog.color.b = level;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }
    MagicSetViewPosition(&effect->pos, 0, &g_MagicFogMatrix);
    SetRotMatrix(&g_MagicFogMatrix);
    g_MagicFogMatrix.t[0] += g_MagicFogShift;
    SetTransMatrix(&g_MagicFogMatrix);
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicFog, &g_cDb->otFront[1], 0, g_BattlePrim);
    g_MagicFogMatrix.t[0] += 0x800;
    SetTransMatrix(&g_MagicFogMatrix);
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicFog, &g_cDb->otFront[1], 0, g_BattlePrim);
    g_MagicFogMatrix.t[0] += 0x800;
    SetTransMatrix(&g_MagicFogMatrix);
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicFog, &g_cDb->otFront[1], 0, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
        g_MagicFogShift += 8;
        if (g_MagicFogShift >= -0x400) {
            g_MagicFogShift -= 0x800;
        }
    }
}
