//! PSYQ=3.3 CC1=2.6.3
#include "s_beam.h"

#ifndef RAY_DRAW
#define RAY_DRAW MagicDrawMainBeam
#define RAY_MODEL g_MagicBeamModel
#define RAY_WIDTH 0x800
#define RAY_FRAMES 10 // before it gets thinner
#endif

extern SBeamRayEffect g_BattleEffectSlots[];

void RAY_DRAW(void) {
    SBeamRayEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    MATRIX* mat = (MATRIX*)0x1F800000;
    VECTOR* scale = (VECTOR*)0x1F800020;
    s32 frame = slot->frame;

    if (frame < RAY_FRAMES) {
        scale->vx = scale->vz = RAY_WIDTH;
        scale->vy = 0x800;
    } else {
        frame -= RAY_FRAMES;
        if (frame < 5) {
            scale->vy = 0x800;
            scale->vx = scale->vz = -(frame * RAY_WIDTH) / 5 + RAY_WIDTH;
        } else {
            slot->state = -1;
            return;
        }
    }

    RotMatrixYXZ(&slot->rot, mat);
    mat->t[0] = slot->pos.vx;
    mat->t[1] = slot->pos.vy;
    mat->t[2] = slot->pos.vz;
    CompMatrix(&g_BattleWorldView.m, mat, mat);
    BattleMatrixOrthonormalize(mat);
    ScaleMatrix(mat, scale);
    VectorNormal((VECTOR*)&mat->t[0], scale);
    mat->t[0] -= (slot->depthBias * scale->vx) >> 12;
    mat->t[1] -= (slot->depthBias * scale->vy) >> 12;
    mat->t[2] -= (slot->depthBias * scale->vz) >> 12;
    SetRotMatrix(mat);
    SetTransMatrix(mat);
    g_MagicPrimBuffer = BattleModelAddPrims(&RAY_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        slot->frame++;
    }
}
