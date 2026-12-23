//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 scale;
    s16 target;
    s16 pad18[4];
} MagicHeartEffect;

extern MagicHeartEffect g_BattleEffectSlots[];
#ifndef GROUND_SCALE
#define GROUND_SCALE g_MagicGroundScale
#define PILLAR_SCALE g_MagicPillarScale
#define SPARKLE_FRAMES 32
#define SPARKLE_ANGLE(frame) ((frame) << 6)
#endif

extern s32 g_MagicGroundScale;
extern s32 g_MagicPillarScale;
extern MATRIX g_MagicGroundMatrix;
extern SpriteRenderDesc g_MagicGround;
extern SpriteRenderDesc g_MagicGroundGlow;
extern RECT g_MagicPaletteRect;
extern u16 g_MagicPalettes[15][16];
extern BattleSpriteDesc g_MagicSparkle;
extern SVECTOR g_MagicPillarRotation;
extern VECTOR g_MagicPillarSize;
extern ModelRenderDesc g_MagicPillar;

void BattleEnqueueLoadImage(RECT* rect, u_long* image);

// Lies on the ground, its colours going round.
void MagicDrawGround(void) {
    MagicHeartEffect* effect = CURRENT_EFFECT;
    MATRIX view;
    s32 frame = effect->frame;
    s32 scale;

    if (frame < 20) {
        scale = frame * GROUND_SCALE / 20;
    } else {
        frame -= 20;
        if (frame < 40) {
            scale = GROUND_SCALE;
        } else {
            frame -= 40;
            if (frame < 10) {
                scale = -GROUND_SCALE * frame / 10 + GROUND_SCALE;
            } else {
                effect->startFrame = EFFECT_DONE;
                return;
            }
        }
    }
    g_MagicGroundMatrix.m[0][0] = g_MagicGroundMatrix.m[2][1] = scale;
    g_MagicGroundMatrix.m[1][2] = -scale;
    g_MagicGroundMatrix.t[0] = effect->pos.vx;
    g_MagicGroundMatrix.t[1] = 0;
    g_MagicGroundMatrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &g_MagicGroundMatrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicGroundGlow, g_cDb->ot, 12, g_MagicPrimBuffer);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicGround, g_cDb->ot, 12, g_MagicPrimBuffer);
    BattleEnqueueLoadImage(&g_MagicPaletteRect, g_MagicPalettes[effect->frame % 15]);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

// Moves towards the middle in an arc.
void MagicDrawSparkle(void) {
    MagicHeartEffect* effect = CURRENT_EFFECT;
    SVECTOR pos;
    s32 frame = effect->frame;

    if (frame < 2) {
        g_MagicSparkle.r = g_MagicSparkle.g = g_MagicSparkle.b = frame << 6;
    } else {
        frame -= 2;
        if (frame < SPARKLE_FRAMES - 2) {
            g_MagicSparkle.r = g_MagicSparkle.g = g_MagicSparkle.b = 128;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }
    pos.vx = effect->pos.vx;
    pos.vy = effect->pos.vy - ((rsin(SPARKLE_ANGLE(effect->frame)) * 1000) >> 12);
    pos.vz = effect->pos.vz;
    BattleSetBillboardMatrix(&pos, effect->scale, 0);
    g_MagicPrimBuffer = BattleEffectSpriteAdd(&g_MagicSparkle, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
    }
}

void MagicDrawPillar(void) {
    MagicHeartEffect* effect = CURRENT_EFFECT;
    MATRIX matrix;
    MATRIX view;
    s32 frame = effect->frame;

    if (frame < 20) {
        g_MagicPillar.color = 128;
        g_MagicPillarSize.vx = g_MagicPillarSize.vz = frame * PILLAR_SCALE / 20;
    } else {
        frame -= 20;
        if (frame < 30) {
            g_MagicPillarSize.vx = g_MagicPillarSize.vz = PILLAR_SCALE;
            g_MagicPillar.color = 128;
        } else {
            frame -= 30;
            if (frame < 10) {
                g_MagicPillarSize.vx = g_MagicPillarSize.vz = PILLAR_SCALE;
                g_MagicPillar.color = -(frame << 7) / 10 + 128;
            } else {
                effect->startFrame = EFFECT_DONE;
                return;
            }
        }
    }
    g_MagicPillarRotation.vy = effect->frame * 32;
    RotMatrixYXZ(&g_MagicPillarRotation, &matrix);
    ScaleMatrix(&matrix, &g_MagicPillarSize);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = 0;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicPillar, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
