//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the target is
    s16 pad14;
    s16 picture;
    s16 length;
    s16 pad1A;
    s16 target;
    s16 pad1E;
} MagicBoltEffect;

extern MagicBoltEffect g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicFlash;
extern ModelRenderDesc g_MagicBall;
extern VECTOR g_MagicBallScale;
extern ModelRenderDesc g_MagicBolt;
extern VECTOR g_MagicBoltScale;
extern SVECTOR g_MagicBoltRotation;
extern u16 g_MagicBoltLevel;
extern u_long* g_MagicBoltModels[7];
extern MATRIX g_MagicPathMatrix;

void MulMatrix0(MATRIX* a, MATRIX* b, MATRIX* out);

void MagicDrawFlash(void) {
    MagicBoltEffect* effect = CURRENT_EFFECT;
    s16 level;

    if (effect->frame < 28) {
        level = 8;
    } else {
        level = 36 - effect->frame;
    }
    BattleSetBillboardMatrix(&effect->pos, (s16)(effect->frame * 200 + 0x2000), 0);
    g_MagicFlash.frameIndex = effect->frame % 2;
    g_MagicFlash.color.r = g_MagicFlash.color.g = g_MagicFlash.color.b = level << 4;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicFlash, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == 36) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Two shells that shrink and turn against each other.
void MagicDrawBall(void) {
    MATRIX matrix;
    MATRIX view;
    SVECTOR rotation;
    MagicBoltEffect* effect = CURRENT_EFFECT;

    rotation.vx = effect->frame << 6;
    rotation.vy = effect->frame << 7;
    rotation.vz = 0;
    RotMatrixYXZ(&rotation, &matrix);
    g_MagicBallScale.vx = g_MagicBallScale.vy = g_MagicBallScale.vz = 0x2000 - effect->frame * 409;
    ScaleMatrix(&matrix, &g_MagicBallScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicBall.color = effect->frame * 6;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBall, g_cDb->ot, 12, g_MagicPrimBuffer);
    rotation.vx = effect->frame << 6;
    rotation.vy = -effect->frame << 7;
    rotation.vz = 0;
    RotMatrixYXZ(&rotation, &matrix);
    g_MagicBallScale.vx = g_MagicBallScale.vy = g_MagicBallScale.vz = 0x1800 - effect->frame * 307;
    ScaleMatrix(&matrix, &g_MagicBallScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBall, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == 20) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Reaches the target after ten frames.
void MagicDrawBolt(void) {
    MATRIX matrix;
    MATRIX view;
    MagicBoltEffect* effect = CURRENT_EFFECT;

    RotMatrixYXZ(&g_MagicBoltRotation, &matrix);
    MulMatrix0(&g_MagicPathMatrix, &matrix, &matrix);
    g_MagicBoltScale.vy = effect->length * effect->frame / 10;
    ScaleMatrix(&matrix, &g_MagicBoltScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicBolt.color = g_MagicBoltLevel * 16;
    g_MagicBolt.model = g_MagicBoltModels[effect->frame % 7];
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBolt, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->frame >= 9) {
            g_MagicBoltLevel--;
        }
        if (++effect->frame == 16) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
