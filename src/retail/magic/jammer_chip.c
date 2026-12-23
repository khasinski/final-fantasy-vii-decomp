//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
#ifdef CHIP_DETACHED
    s16 angle;
    s16 kind;
    s16 pad18[4];
#else
    s16 kind;
    s16 pad16[5];
#endif
} MagicWaveEffect;

extern MagicWaveEffect g_BattleEffectSlots[];
extern MagicWaveEffect g_BattleDetachedSlots[];

#ifndef CHIP_FRAMES
#define CHIP_FRAMES 20
#endif
#ifdef CHIP_DETACHED
#define CURRENT_CHIP (&g_BattleDetachedSlots[g_BattleDetachedCursor])
#define CHIP_PRIM g_BattlePrim
#else
#define CURRENT_CHIP CURRENT_EFFECT
#define CHIP_PRIM g_MagicPrimBuffer
#endif

extern SpriteRenderDesc g_MagicChip;
extern SpriteAnim* g_MagicChipFrames[7];

// Turns while it flies away.
void MagicDrawChip(void) {
    MATRIX matrix;
    MATRIX turn;
    SVECTOR rotation;
    s32 flag;
    MagicWaveEffect* effect = CURRENT_CHIP;
    s16 level;
    s16 i;

    rotation.vx = rotation.vy = 0;
    rotation.vz = effect->frame << 8;
    for (i = 0; i < 3; i++) {
        matrix.m[i][2] = 0;
        matrix.m[i][1] = 0;
        matrix.m[i][0] = 0;
    }
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    RotTrans(&effect->pos, (VECTOR*)matrix.t, &flag);
    matrix.m[0][0] = matrix.m[1][1] = matrix.m[2][2] = 0x1400;
    RotMatrixYXZ(&rotation, &turn);
    MulMatrix(&matrix, &turn);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    level = effect->frame >= CHIP_FRAMES - 8 ? CHIP_FRAMES - effect->frame : 8;
    g_MagicChip.frames = g_MagicChipFrames[effect->kind];
    g_MagicChip.color.r = g_MagicChip.color.g = g_MagicChip.color.b = level << 4;
    CHIP_PRIM = BattleSpriteAnimAdd(&g_MagicChip, g_cDb->ot, 12, CHIP_PRIM);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        if (++effect->frame == CHIP_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
