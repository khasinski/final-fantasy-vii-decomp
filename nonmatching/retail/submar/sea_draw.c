//! PSYQ=3.3 CC1=2.7.2 COMM=true FORCE_ADDR=true

#include "../../../src/retail/submar/sea.h"

// Offset 0xc2fc, 1860 bytes in USA; this version has 1888. What is known:
// - In the loops the original loads work->z0 and its neighbours with lh, here it is lhu with two shifts. The combine
//   pass knows the bits of a pointer that is only set to 0x1F800000, and turns "work + 4" into "work | 4", which is
//   no address, so that it cannot join the load with the extension. Offset 0 always gives lh.
// - The original knows the pointer before the loops (the last test of x1 is lhu with a shift) and not in them, although
//   it is in s0 all the time. A pointer that is unknown everywhere (set a second time to a value that cc1 cannot
//   see) gives lh in the loops, but also in that test. A second variable for the loops moves the first one to a0.
// - No scheduling crosses the place between "near" and "row = 1" in the original.
// - No help: a second assignment of the same address before or in the loops, a copy of the pointer, an inline function,
//   a loop around the loops, bit fields, unions, arrays, casts, s16 locals, FORCE_MEM, CC1=2.6.3, UNROLL.
//   -fno-expensive-optimizations gives lh in the loops, but also in the test of x1; -O1 is far off.
// - The variables of the original have several roles: v1 and a0 hold the heights, the colours and places on the
//   screen; "i" is also the depth.

#define gte_ldsquare(work)                                                                         \
    __asm__ volatile("lwc2 $0,0xB4(%0); lwc2 $1,0xB8(%0); lwc2 $2,0xC0(%0); lwc2 $3,0xC4(%0);"     \
                     "lwc2 $4,0xCC(%0); lwc2 $5,0xD0(%0)" : : "r"(work))

#define NEXT_SQUARE()                                                                              \
    {                                                                                              \
        s32 xy0 = *(s32*)&work->points[1];                                                         \
        s32 y;                                                                                     \
        s32 xy1 = *(s32*)&work->points[3];                                                         \
                                                                                                   \
        *(s32*)&work->points[0] = xy0;                                                             \
        xy0 <<= 16;                                                                                \
        xy0 >>= 16;                                                                                \
        xy0 += SUB_CELL_SIZE;                                                                      \
        work->points[1].x = xy0;                                                                   \
        *(s32*)&work->points[2] = xy1;                                                             \
        xy1 <<= 16;                                                                                \
        xy1 >>= 16;                                                                                \
        xy1 += SUB_CELL_SIZE;                                                                      \
        work->points[3].x = xy1;                                                                   \
        y = (u16)depth[1];                                                                         \
        work->points[1].y = y;                                                                     \
        y = cell[1].floorY;                                                                        \
        cell++;                                                                                    \
        work->points[3].y = y;                                                                     \
        depth[1] = y;                                                                              \
        depth++;                                                                                   \
    }

// Draws the sea floor as a net of lines, and fills the squares around the submarine by their depth.
void SubDrawSeaFloor(void) {
    SeaWork* work = SEA_WORK;
    SubMapCell* cell;
    s16* depth;
    u32 row;
    u32 column;
    s32 i;
    s32 from;
    s32 to;
    s16 x;
    s16 z;
    u32 y0;
    u32 y1;

    work->poly = g_SubSeaPolys[g_SubBuffer];
    work->line = (LINE_F3*)g_SubSeaLines[g_SubBuffer];
    work->ot = g_SubOt[g_SubBuffer];
    work->lineColor = g_SubSeaLineColor | 0x4A000000;
    work->code = g_SubSeaBlend ? 0x32000000 : 0x30000000;
    z = (0x7E0 - g_SubPlayer.viewPos.vz) / SUB_CELL_SIZE;
    x = (g_SubPlayer.viewPos.vx + 0x7E0) / SUB_CELL_SIZE;
    work->z0 = z + g_SubWindowZ[0];
    if (work->z0 >= 64) {
        work->z0 = 63;
    }
    if (work->z0 < 0) {
        work->z0 = 0;
    }
    work->z1 = z + g_SubWindowZ[1];
    if (work->z1 >= 64) {
        work->z1 = 63;
    }
    if (work->z1 < 0) {
        work->z1 = 0;
    }
    work->x0 = x + g_SubWindowX[0];
    if (work->x0 >= 64) {
        work->x0 = 64;
    }
    if (work->x0 < 0) {
        work->x0 = 0;
    }
    work->x1 = x + g_SubWindowX[1];
    if (work->x1 >= 64) {
        work->x1 = 64;
    }
    if (work->x1 < 0) {
        work->x1 = 0;
    }
    for (i = 0; i < 17; i++) {
        work->colors[i] = g_SubColumnColors[i];
    }
    for (i = 0; i < SUB_MAP_SIDE; i++) {
        work->depths[i] = g_SubMapCells[i].floorY;
    }
    work->near = g_SubFov / 2;
    row = 1;
    cell = &g_SubMapCells[SUB_MAP_SIDE];
    {
        s32 edge = 0x7E0;

        work->points[0].z = edge;
        work->points[1].z = edge;
        edge = 0x7A0;
        work->points[2].z = edge;
        work->points[3].z = edge;
    }
    do {
        depth = &work->depths[1];
        column = 1;
        work->points[0].x = work->points[2].x = -0x7E0;
        work->points[1].x = work->points[3].x = -0x7A0;
        work->points[0].y = work->depths[0];
        work->points[1].y = work->depths[1];
        y0 = cell[0].floorY;
        y1 = cell[1].floorY;
        cell++;
        work->points[2].y = y0;
        work->depths[0] = y0;
        work->points[3].y = y1;
        work->depths[1] = y1;
        do {
            gte_ldsquare(work);
            from = work->z0;
            to = work->z1;
            if (row >= (u32)from && row <= (u32)to &&
                (from = work->x0, to = work->x1, column >= (u32)from) && column <= (u32)to) {
                s32 flag;
                s32 z1;
                s32 z2;
                s32 xy0;
                s32 xy1;
                s32 xy2;
                s32 side;
                LINE_F3* line;

                gte_rtpt_b();
                {
                    y0 = (u16)work->points[0].y;
                    y1 = (u16)work->points[1].y;
                    y0 = work->colors[y0 >> 6];
                    y1 = work->colors[y1 >> 6];
                    work->points[0].color = y0;
                    work->points[1].color = y1;
                }
                {
                    y0 = (u16)work->points[2].y;
                    y1 = (u16)work->points[3].y;
                    y0 = work->colors[y0 >> 6];
                    y1 = work->colors[y1 >> 6];
                    work->points[2].color = y0;
                    work->points[3].color = y1;
                }
                gte_readflag_b(flag);
                gte_readsz_b(i, z1, z2);
                gte_readsxy_b(xy0, xy1, xy2);
                gte_nclip_b();
                line = work->line;
                work->flag = flag;
                *(u_long*)&line->r0 = work->lineColor;
                *(u_long*)&line->x0 = xy2;
                *(u_long*)&line->x1 = xy0;
                *(u_long*)&line->x2 = xy1;
                work->xy[0] = xy0;
                gte_readside(side);
                if (side > 0) {
                    if (i < z1) {
                        i = z1;
                    }
                    if (i < z2) {
                        i = z2;
                    }
                    i >>= 2;
                    work->otz = i;
                    line->pad = 0x55555555;
                    if (i >= SUB_OT_LENGTH) {
                        goto next;
                    }
                    work->xy[1] = xy1;
                    work->xy[2] = xy2;
                    if (work->flag >= 0) {
                        u_long* entry;
                        u_long* prim;
                        u32 word0;
                        u32 word1;
                        u32 word2;

                        entry = &work->ot[work->otz];
                        prim = (u_long*)work->line;
                        prim[0] = SUB_ADDR(*entry) | 0x05000000;
                        *entry = SUB_ADDR(prim);
                        prim += sizeof(LINE_F3) / 4;
                        work->line = (LINE_F3*)prim;
                        prim = (u_long*)work->poly;
                        word0 = work->code;
                        word1 = work->points[0].color;
                        word0 |= word1;
                        word1 = work->xy[0];
                        word2 = work->points[1].color;
                        prim[1] = word0;
                        prim[3] = word2;
                        prim[2] = word1;
                        word0 = work->xy[1];
                        word1 = work->points[2].color;
                        word2 = work->xy[2];
                        prim[4] = word0;
                        prim[5] = word1;
                        prim[6] = word2;
                        prim[0] = SUB_ADDR(*entry) | 0x06000000;
                        *entry = SUB_ADDR(prim);
                        prim += sizeof(POLY_G3) / 4;
                        work->poly = (POLY_G3*)prim;
                    } else {
                        SubSeaTriangle(&work->points[0], &work->points[1], &work->points[2]);
                    }
                }
                SubSeaTriangle(&work->points[1], &work->points[3], &work->points[2]);
            next:
                NEXT_SQUARE();
            } else {
                s32 value; // the flag, a depth, then the side of the triangle
                LINE_F3* line;

                gte_rtpt_b();
                NEXT_SQUARE();
                gte_readflag_b(value);
                line = work->line;
                if (value >= 0) {
                    s32 far;
                    s32 z2;
                    s32 xy0;
                    s32 xy1;
                    s32 xy2;

                    gte_readsxy_b(xy0, xy1, xy2);
                    gte_readsz_b(far, value, z2);
                    gte_nclip_b();
                    *(u_long*)&line->r0 = work->lineColor;
                    *(u_long*)&line->x0 = xy2;
                    *(u_long*)&line->x1 = xy0;
                    *(u_long*)&line->x2 = xy1;
                    if (far < value) {
                        far = value;
                    }
                    if (far < z2) {
                        far = z2;
                    }
                    far >>= 2;
                    if (far < SUB_OT_LENGTH) {
                        gte_mfc2(value, 24);
                        line->pad = 0x55555555;
                        if (value > 0) {
                            u_long* entry = &work->ot[far];

                            *(u_long*)line = SUB_ADDR(*entry) | 0x05000000;
                            *entry = SUB_ADDR(line);
                            line++;
                            work->line = line;
                        }
                    }
                }
            }
        } while (++column < SUB_MAP_SIDE);
        row++;
        work->points[1].z = work->points[0].z -= SUB_CELL_SIZE;
        work->points[3].z = work->points[2].z -= SUB_CELL_SIZE;
    } while (row < SUB_MAP_SIDE);
    g_SubSeaPolyCount = ((u32)work->poly - (u32)g_SubSeaPolys[g_SubBuffer]) / sizeof(POLY_G3);
    g_SubSeaLineBytes = (u32)work->line - (u32)g_SubSeaLines[g_SubBuffer];
}
