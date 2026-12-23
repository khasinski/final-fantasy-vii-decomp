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
} MagicWaveEffect;

extern MagicWaveEffect g_BattleEffectSlots[];
extern MagicWaveEffect g_BattleDetachedSlots[];
extern s16 g_BattleDetachedCursor;
extern SpriteRenderDesc g_MagicChip;
extern SpriteAnim* g_MagicChipFrames[7];
extern s16 g_MagicFlashLevel;
extern void* g_BattlePrim;

// Turns while it flies away.
void MagicDrawChip(void) {
    MATRIX matrix;
    MATRIX turn;
    SVECTOR rotation;
    s32 flag;
    MagicWaveEffect* effect = &g_BattleDetachedSlots[g_BattleDetachedCursor];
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
    level = effect->frame >= 4 ? 12 - effect->frame : 8;
    g_MagicChip.frames = g_MagicChipFrames[effect->kind];
    g_MagicChip.color.r = g_MagicChip.color.g = g_MagicChip.color.b = level << 4;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicChip, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        if (++effect->frame == 12) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawFlash(void) {
    MagicWaveEffect* effect = CURRENT_EFFECT;

    g_BattlePrim = BattleAddScreenFlash(g_MagicFlashLevel, g_MagicFlashLevel >> 2, 0);
    if (!g_BattlePaused) {
        if (effect->frame < 16) {
            g_MagicFlashLevel += 15;
        }
        if (effect->frame >= 17) {
            g_MagicFlashLevel -= 15;
        }
        if (++effect->frame == 32) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
