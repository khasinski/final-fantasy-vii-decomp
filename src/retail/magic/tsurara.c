//! PSYQ=3.3 CC1=2.6.3
#include "tsurara.h"

extern u8 g_MagicPages[2][0xC000];
extern SpriteRenderDesc g_MagicChip;
extern SpriteAnim* g_MagicChipFrames[];
extern MATRIX g_MagicChipMatrix;
extern void* g_BattlePrim;

// The lit stage comes back once only this task is left.
void MagicSelectPage(void) {
    MagicTsuraraEffect* effect = CURRENT_EFFECT;

    g_MagicPrimBuffer = g_MagicPages[effect->frame];
    effect->frame ^= 1;
    if (g_BattleEffectCount < 2) {
        BattleFixedPointRampUpdateInit(0, 10);
        effect->startFrame = EFFECT_DONE;
    }
}

MATRIX* MagicSetChipMatrix(SVECTOR* pos, SVECTOR* rotation, s16 scale) {
    long flag;
    s16 i;

    for (i = 0; i < 3; i++) {
        g_MagicChipMatrix.m[0][i] = g_MagicChipMatrix.m[1][i] = g_MagicChipMatrix.m[2][i] = 0;
    }
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    RotTrans(pos, (VECTOR*)g_MagicChipMatrix.t, &flag);
    g_MagicChipMatrix.m[0][0] = g_MagicChipMatrix.m[1][1] = g_MagicChipMatrix.m[2][2] = scale;
    RotMatrixYXZ(rotation, &g_MagicChipMatrix);
    SetRotMatrix(&g_MagicChipMatrix);
    SetTransMatrix(&g_MagicChipMatrix);
    return &g_MagicChipMatrix;
}

void MagicDrawChip(void) {
    MagicTsuraraEffect* effect = &g_BattleDetachedSlots[g_BattleDetachedCursor];
    SVECTOR rotation;

    rotation.vx = rotation.vy = 0;
    rotation.vz = effect->frame << 8;
    MagicSetChipMatrix(&effect->pos, &rotation, 0x1800);
    g_MagicChip.frames = g_MagicChipFrames[effect->picture];
    g_MagicChip.color.r = g_MagicChip.color.g = g_MagicChip.color.b =
        effect->frame >= 12 ? (20 - (u8)effect->frame) * 16 : 0x80;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicChip, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->velocity.vy += 40;
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        if (++effect->frame == 20) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
