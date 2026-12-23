//! PSYQ=3.3 CC1=2.6.3
#include "bushin2.h"

typedef struct {
    s16 state;
    s16 frame;
    SVECTOR pos;
    s16 pad0C[4];
    s16 angle;
    s16 pad16;
    s16 scaleY;
    s16 pad1A[3];
} Bushin2SlashEffect;

extern Bushin2SlashEffect g_BattleEffectSlots[];

void MagicDrawBushinSlashA(void) {
    Bushin2SlashEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    MATRIX mat;
    MATRIX unused;
    s32 flag;

    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    RotTrans(&slot->pos, (VECTOR*)mat.t, &flag);
    g_MagicSlashRotA.vz = slot->angle;
    RotMatrixYXZ(&g_MagicSlashRotA, &mat);
    g_MagicSlashScaleA.vx = (rsin(slot->frame << 8) * 0x7F00) >> 12;
    ScaleMatrix(&mat, &g_MagicSlashScaleA);
    SetRotMatrix(&mat);
    SetTransMatrix(&mat);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicSlashModelA, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++slot->frame == 8) {
            slot->state = -1;
        }
    }
}

void MagicDrawBushinSlashB(void) {
    Bushin2SlashEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    MATRIX mat;
    MATRIX unused;
    s32 flag;

    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    RotTrans(&slot->pos, (VECTOR*)mat.t, &flag);
    g_MagicSlashRotB.vz = slot->angle;
    RotMatrixYXZ(&g_MagicSlashRotB, &mat);
    g_MagicSlashScaleB.vx = (rsin(slot->frame << 8) * 0x7F00) >> 12;
    g_MagicSlashScaleB.vy = slot->scaleY;
    ScaleMatrix(&mat, &g_MagicSlashScaleB);
    SetRotMatrix(&mat);
    SetTransMatrix(&mat);
    SetFarColor(0, 0, 0);
    g_MagicSlashModelB.color = 0x1000 - ((rsin(slot->frame << 8) << 12) >> 12);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicSlashModelB, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        slot->angle += 0x60;
        if (++slot->frame == 8) {
            slot->state = -1;
        }
    }
}
