//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 angle;
    s16 kind;
    s16 scale;
    s16 speed;
    s16 target;
    s16 pad1E;
} MagicAtomicEffect;

extern MagicAtomicEffect g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicPuff;
extern SpriteAnim* g_MagicPuffFrames[5];
extern MATRIX g_MagicDirection;
extern SpriteRenderDesc g_MagicBolt;
extern s16 g_MagicBoltOrder[48];
extern void* g_BattlePrim;

void MulMatrix0(MATRIX* a, MATRIX* b, MATRIX* out);

// Like BattleSetBillboardMatrix, but turned by the given angles.
void MagicSetSpriteMatrix(SVECTOR* pos, SVECTOR* rotation, s16 scale) {
    MATRIX turn;
    MATRIX matrix;
    SVECTOR unused[2];
    s32 flag;
    s16 i;

    for (i = 0; i < 3; i++) {
        matrix.m[2][i] = 0;
        matrix.m[1][i] = 0;
        matrix.m[0][i] = 0;
    }
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    RotTrans(pos, (VECTOR*)matrix.t, &flag);
    matrix.m[0][0] = matrix.m[1][1] = matrix.m[2][2] = scale;
    RotMatrixYXZ(rotation, &turn);
    MulMatrix(&matrix, &turn);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
}

void MagicDrawPuff(void) {
    MagicAtomicEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, effect->kind == 4 ? 0x4000 : 0x2000, 0);
    g_MagicPuff.frameIndex = effect->frame;
    g_MagicPuff.frames = g_MagicPuffFrames[effect->kind];
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicPuff, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == g_MagicPuffFrames[effect->kind]->frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawBolt(void) {
    VECTOR scale;
    VECTOR unused0;
    MATRIX matrix;
    MATRIX unused;
    MATRIX view;
    MagicAtomicEffect* effect = CURRENT_EFFECT;

    RotMatrix(&effect->velocity, &matrix);
    MulMatrix0(&g_MagicDirection, &matrix, &matrix);
    scale.vy = effect->scale;
    scale.vx = scale.vz = 0x2000;
    ScaleMatrix(&matrix, &scale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicBolt.frameIndex = g_MagicBoltOrder[effect->frame];
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicBolt, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        if (++effect->frame == 48) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
