//! PSYQ=3.3 CC1=2.6.3
#include "bushin2.h"

#define SLASH_FRAMES 8

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 pad0C[4];
    s16 angle;
    s16 pad16;
    s16 scaleY;
    s16 pad1A[3];
} Bushin2SlashEffect;

extern Bushin2SlashEffect g_BattleEffectSlots[];

// A ray of the orb on the sword, flat to the screen. Widens and gets narrow again.
void MagicDrawBushinSlashA(void) {
    Bushin2SlashEffect* effect = CURRENT_EFFECT;
    MATRIX mat;
    MATRIX turn; // unused: left over, MagicDrawRing in cho_kyu_ring.c turns its model by it
    s32 flag;

    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    RotTrans(&effect->pos, (VECTOR*)mat.t, &flag);
    g_MagicSlashRotA.vz = effect->angle;
    RotMatrixYXZ(&g_MagicSlashRotA, &mat);
    g_MagicSlashScaleA.vx = (rsin(effect->frame << 8) * 0x7F00) >> 12;
    ScaleMatrix(&mat, &g_MagicSlashScaleA);
    SetRotMatrix(&mat);
    SetTransMatrix(&mat);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicSlashModelA, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == SLASH_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// A ray of the burst below the caster. It also turns.
void MagicDrawBushinSlashB(void) {
    Bushin2SlashEffect* effect = CURRENT_EFFECT;
    MATRIX mat;
    MATRIX turn; // unused: left over, MagicDrawRing in cho_kyu_ring.c turns its model by it
    s32 flag;

    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    RotTrans(&effect->pos, (VECTOR*)mat.t, &flag);
    g_MagicSlashRotB.vz = effect->angle;
    RotMatrixYXZ(&g_MagicSlashRotB, &mat);
    g_MagicSlashScaleB.vx = (rsin(effect->frame << 8) * 0x7F00) >> 12;
    g_MagicSlashScaleB.vy = effect->scaleY;
    ScaleMatrix(&mat, &g_MagicSlashScaleB);
    SetRotMatrix(&mat);
    SetTransMatrix(&mat);
    SetFarColor(0, 0, 0);
    g_MagicSlashModelB.color = 0x1000 - ((rsin(effect->frame << 8) * 0x1000) >> 12);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicSlashModelB, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->angle += 0x60;
        if (++effect->frame == SLASH_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
