//! PSYQ=3.3 CC1=2.7.2 COMM=true FORCE_ADDR=true

#include "../../../src/retail/submar/sea.h"

// Offset 0xc2fc in USA (1860 bytes) and 0xbb28 in JP (2316 bytes): all bytes of both agree, but only with gte_lh and
// gte_lhu below, plain loads in inline assembly. It stays here until somebody decides whether that is acceptable. With C
// loads the three lh alone make 24 bytes too many in both versions.
// JP has the first triangle of a square in this function like the later versions, but the second one as well, and gives
// what crosses the border of the GTE to SubSeaSplit (sea_split.c) by a list of corners in the scratchpad.
// - cc1 (combine) makes lh of a load at an offset only when it does not know the bits of the base. It knows them for a
//   pointer whose only value is 0x1F800000, also through copies and parameters of inline functions.
// - A pointer with a second value that it does not know (tried: "work++; work--;" behind the loops, and in a small
//   program an inline function that returns the pointer) gives all lh of the loop, and the order of the colours nearly
//   by itself. But the last test of x1 before the loops has lhu with a shift in both versions, so there the bits are
//   known. The base is s0 in both places. Two pointers do not explain that: before the loops there is no call, so the
//   first one gets a0 and is copied.
// - Other forms of the loads, each tried in the whole function of JP, give no lh at 4 and 6: inline functions for the
//   range with u32, s16 or a pointer, bit fields, words, a 64 bit word, volatile, a pointer of the block, the pointer
//   fixed to s0. SEA_WORK in place of the pointer gives lh, but each with its own lui in place of s0. In 29000 random
//   programs the only lh at an offset was at 2, from the upper half of the word at 0.
// - SubDrawColumns (floor.c) has both kinds of loads from one base too, t3.
// - The loads stand in pairs before the comparisons and the colours, and nothing is scheduled across them. That fits
//   assembly macros in the original; it is a conclusion from the code around them, not a proof.
// - The values go into plain C: the lh into unsigned comparisons with the row and the column, the lhu through ">> 6"
//   into the index of the colours. None goes to the GTE, and no macro in include/psxsdk loads with lh (gte_ldsv and
//   gte_ldlv0 use lhu).
// - The four lhu are nearly possible in C: 8 lines differ, only registers, when SET_COLORS loads both heights in one
//   "do {} while (0)" and then has one for each colour: "k = h0 >> 6; h0 = work->colors[k];", with k declared outside.
//   cc1 then puts the load of h0 in the register of k (v0), because it sees two values in h0; the target keeps v1.
//   In JP about 90 more forms were tried, also with the variables of the places and the flag: none is better.
// - "do {} while (0)": the notes of the loop end keep the scheduler from mixing "near" and the places of the line with
//   what follows, and raise the weight of "value", which gives it its register.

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

#ifdef RETAIL_JP
// The points 1, 3 and 2.
#define gte_ldsecond(work)                                                                         \
    __asm__ volatile("lwc2 $0,0xC0(%0); lwc2 $1,0xC4(%0); lwc2 $2,0xD8(%0); lwc2 $3,0xDC(%0);"     \
                     "lwc2 $4,0xCC(%0); lwc2 $5,0xD0(%0)" : : "r"(work))

// A corner goes to SubSeaSplit by words.
#define COPY_CORNER(to, from)                                                                      \
    word0 = ((s32*)&(from))[0];                                                                    \
    word1 = ((s32*)&(from))[1];                                                                    \
    word2 = ((s32*)&(from))[2];                                                                    \
    ((s32*)&(to))[0] = word0;                                                                      \
    ((s32*)&(to))[1] = word1;                                                                      \
    ((s32*)&(to))[2] = word2

#define SPLIT_CORNERS()                                                                            \
    work->level = 0;                                                                               \
    work->corner = corners;                                                                        \
    SubSeaSplit()
#endif

// Draws the sea floor as a net of lines, and fills the squares around the submarine by their depth.
void SubDrawSeaFloor(void) {
    SeaWork* work = SEA_WORK;
    SubMapCell* cell;
    s16* depth;
#ifdef RETAIL_JP
    SeaPoint* corners;
#endif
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
#ifdef RETAIL_JP
        work->maxLevel = g_SubSeaMaxLevel;
#endif
    } while (0);
    row = 1;
    cell = &g_SubMapCells[SUB_MAP_SIDE];
#ifdef RETAIL_JP
    corners = work->corners;
#endif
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
#ifdef RETAIL_JP
                        s32 word0;
                        s32 word1;
                        s32 word2;

                        COPY_CORNER(work->corners[0], work->points[0]);
                        COPY_CORNER(work->corners[1], work->points[1]);
                        COPY_CORNER(work->corners[2], work->points[2]);
                        SPLIT_CORNERS();
#else
                        SubSeaTriangle(&work->points[0], &work->points[1], &work->points[2]);
#endif
                    }
                }
#ifdef RETAIL_JP
                gte_ldsecond(work);
                gte_rtpt();
                {
                    s32 word0;
                    s32 word1;
                    s32 word2;

                    COPY_CORNER(work->corners[0], work->points[1]);
                    COPY_CORNER(work->corners[1], work->points[3]);
                    COPY_CORNER(work->corners[2], work->points[2]);
                }
                {
                    s32 flag; // then the side of the triangle
                    s32 far;
                    s32 z1;
                    s32 z2;
                    s32 xy0;
                    s32 xy1;
                    s32 xy2;
                    POLY_G3* poly;

                    gte_readflag_b(flag);
                    gte_readsz_s(far, z1, z2);
                    gte_readsxy_b(xy0, xy1, xy2);
                    gte_nclip_b();
                    work->flag = flag;
                    poly = work->poly;
                    *(u_long*)&poly->r0 = work->code | work->points[1].color;
                    *(u_long*)&poly->x0 = xy0;
                    *(u_long*)&poly->x1 = xy1;
                    *(u_long*)&poly->x2 = xy2;
                    if (far < z1) {
                        far = z1;
                    }
                    if (far < z2) {
                        far = z2;
                    }
                    far >>= 2;
                    work->otz = far;
                    gte_readopz_b(flag);
                    if (far < SUB_OT_LENGTH && flag > 0) {
                        if (work->flag >= 0) {
                            POLY_G3* poly;
                            u_long* entry;
                            u32 color1;
                            u32 color2;

                            poly = work->poly;
                            color1 = work->points[3].color;
                            color2 = work->points[2].color;
                            *(u_long*)&poly->r1 = color1;
                            *(u_long*)&poly->r2 = color2;
                            entry = &work->ot[work->otz];
                            *(u_long*)poly = SUB_ADDR(*entry) | SUB_LENGTH(POLY_G3);
                            *entry = SUB_ADDR(poly);
                            poly++;
                            work->poly = poly;
                        } else {
                            SPLIT_CORNERS();
                        }
                    }
                }
#else
                SubSeaTriangle(&work->points[1], &work->points[3], &work->points[2]);
#endif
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
