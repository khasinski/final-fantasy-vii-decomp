//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define STREAM_STEPS 32
#define STREAM_HEIGHT 240
#define STREAM_WIDTH 240

// A textured strip whose steps sway from side to side.
void MagicDrawStream(s16 width, s16 phase, s16 step, s16 level) {
    SVECTOR corners[4];
    s32 p;
    s32 flag;
    s32 otz;
    u16 clut;
    u16 tpage;
    s32 color;
    POLY_FT4* prim;
    s16 left;
    s16 right;
    s16 top;
    s16 bottom;
    s16 i;

    color = 0x2E000000 | (level << 16) | (level << 8) | level;
    tpage = GetTPage(0, 1, 0x340, 0);
    clut = GetClut(0x80, 0x1E4);
    prim = (POLY_FT4*)g_MagicPrimBuffer;
    for (i = 0; i < STREAM_STEPS; i++) {
        left = (rsin(phase + i * step) * width) >> 12;
        right = (rsin(phase + (i + 1) * step) * width) >> 12;
        top = i * STREAM_HEIGHT / STREAM_STEPS;
        bottom = (i + 1) * STREAM_HEIGHT / STREAM_STEPS;
        corners[0].vx = left - STREAM_WIDTH / 2;
        corners[1].vx = left + STREAM_WIDTH / 2;
        corners[2].vx = right - STREAM_WIDTH / 2;
        corners[3].vx = right + STREAM_WIDTH / 2;
        corners[0].vy = corners[1].vy = top - STREAM_HEIGHT / 2;
        corners[2].vy = corners[3].vy = bottom - STREAM_HEIGHT / 2;
        corners[0].vx *= 8;
        corners[1].vx *= 8;
        corners[2].vx *= 8;
        corners[3].vx *= 8;
        corners[0].vy *= 8;
        corners[1].vy *= 8;
        corners[2].vy *= 8;
        corners[3].vy *= 8;
        corners[0].vz = corners[1].vz = corners[2].vz = corners[3].vz = 0;
        otz = RotTransPers4(&corners[0], &corners[1], &corners[2], &corners[3], (s32*)&prim->x0, (s32*)&prim->x1,
            (s32*)&prim->x2, (s32*)&prim->x3, &p, &flag);
        if (otz > 0) {
            prim->tag = 0x09000000;
            *(u32*)&prim->r0 = color;
            prim->u0 = prim->u2 = 0;
            prim->u1 = prim->u3 = STREAM_WIDTH;
            prim->v0 = prim->v1 = top;
            prim->v2 = prim->v3 = bottom;
            prim->tpage = tpage;
            prim->clut = clut;
            AddPrim(&g_cDb->ot[otz >> 2], prim);
            prim++;
        }
    }
    g_MagicPrimBuffer = (u8*)prim;
}
