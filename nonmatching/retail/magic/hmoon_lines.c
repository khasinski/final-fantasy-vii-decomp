//! PSYQ=3.3 CC1=2.6.3
// hmoon 0x5E8, one instruction in another place: the original adds tpageBase to the row before the store of u0, here it
// comes after it. The row is set at the head of the body and shifted later: a variable with two values is no counter
// for the loop pass, so clut and tpage are not turned into counters of their own. With the four words stored in the
// order 0, 1, 2, 3 the order of the instructions is right, but clut and tpage change their registers.
#include "../../../src/retail/magic/hmoon.h"

// The picture goes on screen line by line, every line a little to the side of the last.
void MagicAddMoonLines(MagicMoonWork* work) {
    POLY_FT4* poly = g_MagicPrimBuffer;
    s32 angle = work->swayAngle;
    s32 grey = work->grey;
    s32 left;
    s32 right;
    s32 color;
    s32 sway;
    s32 clut;
    s32 tpage;
    s32 clutBase;
    s32 tpageBase;
    s32 i;
    s32 row;

    work->vertices[0].vx = -0x400;
    work->vertices[0].vy = -0x400;
    work->vertices[0].vz = 0;
    work->vertices[1].vx = 0x400;
    work->vertices[1].vy = -0x400;
    work->vertices[1].vz = 0;
    work->vertices[2].vx = -0x400;
    work->vertices[2].vy = -0x3F8;
    work->vertices[2].vz = 0;
    work->vertices[3].vx = 0x400;
    work->vertices[3].vy = -0x3F8;
    work->vertices[3].vz = 0;
    color = (grey << 16) | (grey << 8) | grey;
    left = work->vertices[0].vx;
    right = work->vertices[1].vx;
    sway = 0;
    if (work->swayWidth != 0) {
        sway = (rsin(angle) * work->swayWidth) >> 12;
        angle += work->swayStep;
    }
    work->vertices[0].vx += sway;
    work->vertices[1].vx += sway;
    clutBase = 0x78080000;
    tpageBase = 0x2C00FF;
    for (i = 0; i < MOON_LINES; i++, poly++) {
        row = i;
        sway = 0;
        if (work->swayWidth != 0) {
            sway = (rsin(angle) * work->swayWidth) >> 12;
            angle += work->swayStep;
        }
        work->vertices[2].vx = left + sway;
        work->vertices[3].vx = right + sway;
        work->otz = RotAverage4(&work->vertices[0], &work->vertices[1], &work->vertices[2], &work->vertices[3],
                                (long*)&poly->x0, (long*)&poly->x1, (long*)&poly->x2, (long*)&poly->x3, &work->p,
                                &work->flag);
        work->vertices[0].vx = work->vertices[2].vx;
        work->vertices[1].vx = work->vertices[3].vx;
        work->vertices[0].vy = work->vertices[2].vy;
        work->vertices[1].vy = work->vertices[3].vy;
        work->vertices[2].vy += 8;
        work->vertices[3].vy += 8;
        row <<= 8;
        clut = clutBase + row;
        tpage = tpageBase + row;
        *(s32*)&poly->u0 = clut;
        *(s32*)&poly->u2 = clut + 0x100;
        *(s32*)&poly->u1 = tpage;
        *(s32*)&poly->u3 = tpage + 0x100;
        *(s32*)&poly->r0 = color;
        setlen(poly, 9);
        if (work->semiTrans) {
            setcode(poly, 0x2E);
        } else {
            setcode(poly, 0x2C);
        }
        addPrim(&g_cDb->ot[work->otz >> 2], poly);
    }
    g_MagicPrimBuffer = poly;
}
