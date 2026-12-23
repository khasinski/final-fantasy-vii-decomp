//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct VahamutSparkSlot {
    s16 state;
    s16 frame;
    s16 radius;
    s16 step;
    s16 pad8[2];
    SVECTOR rot;
    s16 pad14[6];
} VahamutSparkSlot;

typedef struct VahamutLineWork {
    SVECTOR p0;
    SVECTOR p1;
    MATRIX mat;
    s32 otz;
    s32 p;
    s32 flag;
} VahamutLineWork;

extern VahamutSparkSlot g_BattleEffectSlots[];
extern void* g_BattlePrim;
extern VahamutLineWork* g_MagicVahamutLineWork;
extern SVECTOR g_MagicVahamutOrigin;
extern MATRIX g_MagicVahamutCameraMat;

extern s32 MagicEase(s32 t, s32 mode);

void MagicVahamutSparkLine(void) {
    VahamutSparkSlot* slot = &g_BattleEffectSlots[g_BattleEffectCursor];
    LINE_G2* line;
    s32 ease;

    if (g_BattlePaused == 0) {
        slot->radius += slot->step;
    }

    RotMatrixYXZ(&slot->rot, &g_MagicVahamutLineWork->mat);
    g_MagicVahamutLineWork->mat.t[0] = g_MagicVahamutOrigin.vx;
    g_MagicVahamutLineWork->mat.t[1] = g_MagicVahamutOrigin.vy;
    g_MagicVahamutLineWork->mat.t[2] = g_MagicVahamutOrigin.vz;
    CompMatrix(&g_MagicVahamutCameraMat, &g_MagicVahamutLineWork->mat, &g_MagicVahamutLineWork->mat);

    SetRotMatrix(&g_MagicVahamutLineWork->mat);
    SetTransMatrix(&g_MagicVahamutLineWork->mat);

    line = (LINE_G2*)g_BattlePrim;
    ease = MagicEase((slot->frame << 12) / 10, 0x1FF);

    g_MagicVahamutLineWork->p0.vx = slot->radius;
    g_MagicVahamutLineWork->p0.vy = 0;
    g_MagicVahamutLineWork->p0.vz = 0;

    g_MagicVahamutLineWork->p1.vx = slot->radius + (((0x1000 - ease) * 500) >> 12);
    g_MagicVahamutLineWork->p1.vz = 0;
    g_MagicVahamutLineWork->p1.vy = 0;

    g_MagicVahamutLineWork->otz = RotTransPers3(
        &g_MagicVahamutLineWork->p0, &g_MagicVahamutLineWork->p1, &g_MagicVahamutLineWork->p1,
        (long*)&line->x0, (long*)&line->x1, (long*)&line->x1,
        (long*)&g_MagicVahamutLineWork->p, (long*)&g_MagicVahamutLineWork->flag
    );

    if ((g_MagicVahamutLineWork->flag & 0x60000) == 0) {
        line->tag = 0x04000000;
        *(u32*)&line->r0 = 0x5200FFFF;
        *(u32*)&line->r1 = 0x02008080;
        AddPrim(&g_cDb->ot[g_MagicVahamutLineWork->otz >> 2], line);
        g_BattlePrim = line + 1;
    }

    if (g_BattlePaused == 0) {
        slot->frame++;
        if (slot->frame >= 10) {
            slot->state = -1;
        }
    }
}
