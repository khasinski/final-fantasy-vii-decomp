//! PSYQ=3.3 CC1=2.6.3
#include "s_beam.h"

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    SVECTOR rot;
    s16 pad14[6];
} SBeamCoreEffect;

extern SBeamCoreEffect g_BattleEffectSlots[];

void MagicDrawBeamCore(void) {
    SBeamCoreEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    MATRIX* mat = (MATRIX*)0x1F800000;
    VECTOR* scale = (VECTOR*)0x1F800020;
    MATRIX* out = (MATRIX*)0x1F800030;
    s32 frame = slot->frame;

    if (frame < 5) {
        g_MagicCoreModel.color = 0;
    } else {
        frame -= 5;
        if (frame < 15) {
            g_MagicCoreModel.color = (frame << 12) / 15;
        } else {
            slot->state = -1;
            return;
        }
    }

    scale->vx = scale->vy = scale->vz = (slot->frame << 12) / 20;
    RotMatrixYXZ(&slot->rot, mat);
    mat->t[0] = slot->pos.vx;
    mat->t[1] = slot->pos.vy;
    mat->t[2] = slot->pos.vz;
    ScaleMatrix(mat, scale);
    CompMatrix(&g_BattleWorldView.m, mat, out);
    SetRotMatrix(out);
    SetTransMatrix(out);
    SetFarColor(0, 0, 0);

    g_MagicCoreModel.model = g_MagicCoreMesh0;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicCoreModel, g_cDb->ot, 12, g_MagicPrimBuffer);

    g_MagicCoreModel.model = g_MagicCoreMesh1;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicCoreModel, g_cDb->ot, 12, g_MagicPrimBuffer);

    RotMatrixYXZ(&g_MagicCoreRot, mat);
    scale->vx = scale->vy = scale->vz = scale->vx * 2;
    ScaleMatrix(mat, scale);
    CompMatrix(&g_BattleWorldView.m, mat, out);
    SetRotMatrix(out);

    g_MagicCoreModel.model = g_MagicCoreMesh2;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicCoreModel, g_cDb->ot, 12, g_MagicPrimBuffer);

    if (!g_BattlePaused) {
        slot->frame++;
    }
}
