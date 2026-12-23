//! PSYQ=3.3 CC1=2.6.3
// hmoon: the function at 0x5E8 of the overlay; the registers of the primitive's words differ.
#include "hmoon.h"

// The picture goes on screen line by line, every line a little to the side of the last.
void MagicAddMoonLines(MagicMoonWork* work) {
    POLY_FT4* poly = g_MagicPrimBuffer;
    s32 angle = work->swayAngle;
    s32 grey = work->grey;
    s32 color;
    s32 left;
    s32 right;
    s32 sway;
    s32 clut;
    s32 tpage;
    s32 i;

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
    for (i = 0; i < MOON_LINES; i++, poly++) {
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
        clut = (i << 8) + 0x78080000;
        tpage = (i << 8) + 0x2C00FF;
        *(s32*)&poly->u0 = clut;
        *(s32*)&poly->u1 = tpage;
        *(s32*)&poly->u2 = clut + 0x100;
        *(s32*)&poly->u3 = tpage + 0x100;
        setlen(poly, 9);
        *(s32*)&poly->r0 = color;
        setcode(poly, work->semiTrans == 0 ? 0x2C : 0x2E);
        addPrim(&g_cDb->ot[work->otz >> 2], poly);
    }
    g_MagicPrimBuffer = poly;
}
