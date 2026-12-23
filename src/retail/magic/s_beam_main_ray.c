//! PSYQ=3.3 CC1=2.6.3
#include "s_beam.h"

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    SVECTOR rot;
    s16 pad14[2];
    s16 depthBias;
    s16 pad1A[3];
} SBeamRayEffect;

extern SBeamRayEffect g_BattleEffectSlots[];

void MagicDrawMainBeam(void) {
    SBeamRayEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    MATRIX* mat = (MATRIX*)0x1F800000;
    VECTOR* scale = (VECTOR*)0x1F800020;
    s32 frame = slot->frame;

    if (frame < 10) {
        scale->vx = scale->vz = 0x800;
        scale->vy = 0x800;
    } else {
        frame -= 10;
        if (frame < 5) {
            scale->vy = 0x800;
            scale->vx = scale->vz = (-(frame << 11)) / 5 + 0x800;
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
    g_MagicPrim = BattleModelAddPrims(&g_MagicBeamModel, g_cDb->ot, 12, g_MagicPrim);
    if (!g_BattlePaused) {
        slot->frame++;
    }
}
