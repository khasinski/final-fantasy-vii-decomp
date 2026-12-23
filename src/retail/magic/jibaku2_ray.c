//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 elevation;
    s16 heading;
    s16 pad18[4];
} MagicRayEffect;

extern MagicRayEffect g_BattleDetachedSlots[];
extern s16 g_BattleDetachedCursor;
extern SpriteRenderDesc g_MagicRay;
extern void* g_BattlePrim;

void MagicDrawRay(void) {
    MATRIX turn;
    MATRIX matrix;
    SVECTOR rotation;
    s32 flag;
    s16 i;
    MagicRayEffect* effect = &g_BattleDetachedSlots[g_BattleDetachedCursor];

    for (i = 0; i < 3; i++) {
        matrix.m[2][i] = 0;
        matrix.m[1][i] = 0;
        matrix.m[0][i] = 0;
    }
    rotation.vz = effect->elevation + 0x400;
    rotation.vx = 0;
    rotation.vy = effect->heading;
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    RotTrans(&effect->pos, (VECTOR*)matrix.t, &flag);
    matrix.m[0][0] = matrix.m[1][1] = matrix.m[2][2] = 0x6000;
    MulMatrix(&matrix, &g_BattleWorldView.m);
    RotMatrixYXZ(&rotation, &turn);
    MulMatrix(&matrix, &turn);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    g_MagicRay.color.r = g_MagicRay.color.g = g_MagicRay.color.b = 128 - effect->frame * 16;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicRay, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        if (++effect->frame == 8) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
