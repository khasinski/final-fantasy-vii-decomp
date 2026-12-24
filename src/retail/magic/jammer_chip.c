//! PSYQ=3.3 CC1=2.6.3
#ifdef CHIP_DETACHED
#include "effect.h"

#define CHIP_KINDS 7

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 angle;
    s16 kind;
    s16 pad18[4];
} MagicJammerEffect;

extern MagicJammerEffect g_BattleDetachedSlots[];

#define CURRENT_CHIP (&g_BattleDetachedSlots[g_BattleDetachedCursor])
#define CHIP_PRIM g_BattlePrim
#else
#include "jammer.h"

#define CURRENT_CHIP CURRENT_EFFECT
#define CHIP_PRIM g_MagicPrimBuffer
#endif

extern SpriteRenderDesc g_MagicChip;
extern SpriteAnim* g_MagicChipFrames[CHIP_KINDS];

// Turns while it flies and fades in its last eight frames.
void MagicDrawChip(void) {
    MATRIX matrix;
    MATRIX turn;
    SVECTOR rotation;
    s32 flag;
    MagicJammerEffect* effect = CURRENT_CHIP;
    s16 level;
    s16 i;

    rotation.vx = rotation.vy = 0;
    rotation.vz = effect->frame << 8;
    for (i = 0; i < 3; i++) {
        matrix.m[i][0] = matrix.m[i][1] = matrix.m[i][2] = 0;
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
