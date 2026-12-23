//! PSYQ=3.3 CC1=2.7.2 COMM=true FORCE_ADDR=true

#include "../../../src/retail/submar/sea.h"

// Offset 0xc2fc in USA: all 1860 bytes agree, but only with gte_lh and gte_lhu below, plain loads in inline assembly.
// It stays here until somebody decides whether that is acceptable. With C loads 1884 bytes and 12 lines differ for the
// three lh alone.
// - cc1 knows that the pointer is 0x1F800000 and makes lhu with two shifts of C loads at an offset. In 29000 random
//   programs the only lh at an offset was at 2, from the upper half of the word at 0, which cannot explain 4 and 6.
// - The loads stand in pairs before the comparisons and the colours, and nothing is scheduled across them. That fits
//   assembly macros in the original; it is a conclusion from the code around them, not a proof.
// - The values go into plain C: the lh into unsigned comparisons with the row and the column, the lhu through ">> 6"
//   into the index of the colours. None goes to the GTE, and no macro in include/psxsdk loads with lh (gte_ldsv and
//   gte_ldlv0 use lhu).
// - The four lhu are nearly possible in C: 8 lines differ, only registers, when SET_COLORS loads both heights in one
//   "do {} while (0)" and then has one for each colour: "k = h0 >> 6; h0 = work->colors[k];", with k declared outside.
//   cc1 then puts the load of h0 in the register of k (v0), because it sees two values in h0; the target keeps v1.
// - "do {} while (0)": the notes of the loop end keep the scheduler from mixing "near" and the places of the line with
//   what follows, and raise the weight of "value", which gives it its register.

extern u32 g_SubSeaColors[17]; // in sea.h of claude2/review-s; drop this line after the merge

// Halfwords at an offset of the scratchpad.
#define gte_lh(value, base, offset) __asm__ volatile("lh %0,%2(%1)" : "=r"(value) : "r"(base), "i"(offset))
#define gte_lhu(value, base, offset) __asm__ volatile("lhu %0,%2(%1)" : "=r"(value) : "r"(base), "i"(offset))
#define gte_readopz_b(value) __asm__ volatile("mfc2 %0,$24" : "=r"(value))
#define gte_readsz_s(z0, z1, z2)                                                                   \
    gte_mfc2(z0, 17);                                                                              \
    gte_mfc2(z1, 18);                                                                              \
    gte_mfc2(z2, 19)
#define gte_ldsquare(work)                                                                         \
    __asm__ volatile("lwc2 $0,0xB4(%0); lwc2 $1,0xB8(%0); lwc2 $2,0xC0(%0); lwc2 $3,0xC4(%0);"     \
                     "lwc2 $4,0xCC(%0); lwc2 $5,0xD0(%0)" : : "r"(work))

// Loads x0 and x1, then gives the column.
#define READ_COLUMNS(from, to, column)                                                             \
    ({                                                                                             \
        from = work->x0;                                                                           \
        gte_lh(to, work, 2);                                                                       \
        column;                                                                                    \
    })

#define SET_COLORS(point0, point1, offset0, offset1)                                               \
    {                                                                                              \
        u32 color0;                                                                                \
        u32 color1;                                                                                \
                                                                                                   \
        gte_lhu(color0, work, offset0);                                                            \
        gte_lhu(color1, work, offset1);                                                            \
        color0 = work->colors[color0 >> 6];                                                        \
        color1 = work->colors[color1 >> 6];                                                        \
        (point0).color = color0;                                                                   \
        (point1).color = color1;                                                                   \
    }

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
        y = (u16)depth[1];                                                                         \
        xy1 += SUB_CELL_SIZE;                                                                      \
        work->points[3].x = xy1;                                                                   \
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
        work->colors[i] = g_SubSeaColors[i];
    }
    for (i = 0; i < SUB_MAP_SIDE; i++) {
        work->depths[i] = g_SubMapCells[i].floorY;
    }
    do {
        work->near = g_SubFov / 2;
    } while (0);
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
        u16 y0 = work->depths[0];
        u16 y1 = work->depths[1];

        depth = &work->depths[1];
        column = 1;
        work->points[2].x = work->points[0].x = -0x7E0;
        work->points[3].x = work->points[1].x = -0x7A0;
        work->points[0].y = y0;
        work->points[1].y = y1;
        y0 = cell[0].floorY;
        y1 = cell[1].floorY;
        cell++;
        work->points[2].y = y0;
        work->depths[0] = y0;
        work->points[3].y = y1;
        work->depths[1] = y1;
        do {
            gte_ldsquare(work);
            gte_lh(from, work, 4); // z0 and z1
            gte_lh(to, work, 6);
            if (row >= (u32)from && row <= (u32)to &&
                READ_COLUMNS(from, to, column) >= (u32)from && column <= (u32)to) {
                s32 flag;
                s32 z1;
                s32 z2;
                s32 xy0;
                s32 xy1;
                s32 xy2;
                s32 side;
                LINE_F3* line;

                gte_rtpt_b();
                SET_COLORS(work->points[0], work->points[1], 0xB6, 0xC2);
                SET_COLORS(work->points[2], work->points[3], 0xCE, 0xDA);
                gte_readflag_b(flag);
                gte_readsz_s(i, z1, z2);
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
                do {
                    gte_readflag_b(value);
                } while (0);
                line = work->line;
                if (value >= 0) {
                    s32 far;
                    s32 z2;
                    s32 xy0;
                    s32 xy1;
                    s32 xy2;

                    gte_readsxy_b(xy0, xy1, xy2);
                    gte_readsz_s(far, value, z2);
                    gte_nclip_b();
                    do {
                        u32 color = work->lineColor;

                        *(u_long*)&line->x0 = xy2;
                        *(u_long*)&line->x1 = xy0;
                        *(u_long*)&line->x2 = xy1;
                        *(u_long*)&line->r0 = color;
                    } while (0);
                    MAX_DEPTH(far, value, z2);
                    far >>= 2;
                    if (far < SUB_OT_LENGTH) {
                        gte_readopz_b(value);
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
