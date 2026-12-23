//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

void MagicAddLine(SVECTOR* from, SVECTOR* to, u32 color) {
    LINE_G2* line;
    long p;
    long flag;
    s32 depth;

    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    line = g_MagicPrimBuffer;
    depth = RotTransPers(from, (long*)&line->x0, &p, &flag);
    RotTransPers(to, (long*)&line->x1, &p, &flag);
    setlen(line, 4);
    *(u32*)&line->r0 = color;
    *(u32*)&line->r1 = color;
    setcode(line, 0x52);
    addPrim(&g_cDb->ot[depth >> 2], line);
    line++;
    g_MagicPrimBuffer = line;
}
