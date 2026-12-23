//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 scale;
    s16 depth;
    s16 pad18;
    s16 angle;
    s16 picture;
    s16 pad1E;
} MagicNeedleEffect;

extern MagicNeedleEffect g_BattleEffectSlots[];
extern s32 g_MagicPuffFrameCount; // of its animation
extern SpriteRenderDesc g_MagicPuff;
extern s32 g_MagicStarFrameCount; // of its animation
extern SpriteRenderDesc g_MagicStar;
extern SVECTOR g_MagicTurn;

void MagicDrawPuff(void) {
    MagicNeedleEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, effect->scale, effect->depth);
    g_MagicPuff.frameIndex = effect->frame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicPuff, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame >= g_MagicPuffFrameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Like a billboard, but turned about the axis of the view.
void MagicSetTurnedMatrix(SVECTOR* pos, s16 scale, s16 angle) {
    MATRIX turn;
    MATRIX matrix = {0};
    VECTOR direction;
    s32 flag;

    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    RotTrans(pos, (VECTOR*)matrix.t, &flag);
    VectorNormal((VECTOR*)matrix.t, &direction);
    matrix.m[0][0] = matrix.m[1][1] = matrix.m[2][2] = scale;
    g_MagicTurn.vz = angle;
    RotMatrixYXZ(&g_MagicTurn, &turn);
    MulMatrix(&matrix, &turn);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
}

void MagicDrawStar(void) {
    MagicNeedleEffect* effect = CURRENT_EFFECT;

    MagicSetTurnedMatrix(&effect->pos, effect->scale, effect->angle);
    g_MagicStar.frameIndex = effect->picture;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicStar, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->angle += 0x80;
        effect->velocity.vy += 32;
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        if (++effect->frame >= g_MagicStarFrameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
