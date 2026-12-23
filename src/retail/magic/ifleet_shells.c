//! PSYQ=3.5
#include "ifleet.h"

extern IfleetEffect g_BattleEffectSlots[];
extern ModelRenderDesc g_MagicShell;
extern SVECTOR g_MagicShellAngles;

void ScaleMatrixL(MATRIX* matrix, VECTOR* scale);

// Two shells of fire around Ifrit, which rise, then grow and fade out.
void MagicDrawIfleetShells(void) {
    IfleetEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    MATRIX* scratch = (MATRIX*)0x1F800000;
    VECTOR* inner = (VECTOR*)0x1F800020;
    VECTOR* outer = (VECTOR*)0x1F800030;
    s32 frame = slot->frame;
    s32 height;
    s32 growth;
    s32 size;
    s32 fade;

    if (frame < 30) {
        inner->vx = inner->vy = inner->vz = 0x1A00;
        outer->vx = outer->vy = outer->vz = 0x1C00;
        g_MagicShell.color = 0;
        height = -(frame * 2000) / 30 - 1200;
    } else {
        frame -= 30;
        if (frame < 50) {
            growth = frame * 0x5000 / 50 + 0x1000;
            inner->vy = growth * 0x1A00 >> 12;
            outer->vx = growth * 0x1C00 >> 12;
            fade = (frame << 12) / 50;
            size = fade + 0x1000;
            inner->vx = inner->vz = size * 0x1A00 >> 12;
            outer->vy = outer->vz = size * 0x1C00 >> 12;
            g_MagicShell.color = fade;
            height = -3200;
        } else {
            slot->state = -1;
            return;
        }
    }
    SetFarColor(0, 0, 0);
    g_MagicShellAngles.vy = slot->frame * 0x40;
    RotMatrixYXZ(&g_MagicShellAngles, scratch);
    ScaleMatrixL(scratch, inner);
    scratch->t[0] = 0;
    scratch->t[1] = height;
    scratch->t[2] = 0;
    CompMatrix(&g_MagicView, scratch, scratch);
    SetRotMatrix(scratch);
    SetTransMatrix(scratch);
    g_BattlePrim = BattleModelAddPrims(&g_MagicShell, g_cDb->ot, 12, g_BattlePrim);
    g_MagicShellAngles.vy = slot->frame * 0x40;
    RotMatrixYXZ(&g_MagicShellAngles, scratch);
    ScaleMatrixL(scratch, outer);
    scratch->t[0] = 0;
    scratch->t[1] = height;
    scratch->t[2] = 0;
    CompMatrix(&g_MagicView, scratch, scratch);
    SetRotMatrix(scratch);
    SetTransMatrix(scratch);
    g_BattlePrim = BattleModelAddPrims(&g_MagicShell, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        slot->frame++;
    }
}
