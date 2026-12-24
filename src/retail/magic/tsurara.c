//! PSYQ=3.3 CC1=2.6.3
#include "tsurara.h"

#define CHIP_FRAMES 20

extern SpriteRenderDesc g_MagicChip;
extern SpriteAnim* g_MagicChipFrames[];
extern MATRIX g_MagicChipMatrix;

// The scale has no effect: RotMatrixYXZ sets the whole rotation part anew.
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

// A chip of ice is thrown up, falls and gets darker.
void MagicDrawChip(void) {
    MagicTsuraraEffect* effect = CURRENT_DETACHED;
    SVECTOR rotation;

    rotation.vx = rotation.vy = 0;
    rotation.vz = effect->frame << 8;
    MagicSetChipMatrix(&effect->pos, &rotation, 0x1800);
    g_MagicChip.frames = g_MagicChipFrames[effect->picture];
    g_MagicChip.color.r = g_MagicChip.color.g = g_MagicChip.color.b =
        effect->frame >= CHIP_FRAMES - 8 ? (CHIP_FRAMES - (u8)effect->frame) * 16 : 0x80;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicChip, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->velocity.vy += 40;
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        if (++effect->frame == CHIP_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
