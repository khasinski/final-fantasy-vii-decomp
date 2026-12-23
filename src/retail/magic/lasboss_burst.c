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
} MagicRiseEffect;

extern MagicRiseEffect g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicBurst;
extern s32 g_MagicBurstFrameCount; // of its animation
extern void* g_BattlePrim;

void MagicDrawBurst(void) {
    MATRIX turn;
    MATRIX matrix;
    SVECTOR unused;
    s32 flag;
    MagicRiseEffect* effect = CURRENT_EFFECT;
    s16 i;

    for (i = 0; i < 3; i++) {
        matrix.m[2][i] = 0;
        matrix.m[1][i] = 0;
        matrix.m[0][i] = 0;
    }
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    RotTrans(&effect->pos, (VECTOR*)matrix.t, &flag);
    matrix.m[0][0] = matrix.m[1][1] = matrix.m[2][2] = 0x3000;
    RotMatrixYXZ(&effect->velocity, &turn);
    MulMatrix(&matrix, &turn);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    g_MagicBurst.frameIndex = effect->frame;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicBurst, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        if (++effect->frame == g_MagicBurstFrameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
