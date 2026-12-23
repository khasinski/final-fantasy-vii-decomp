//! PSYQ=3.3 CC1=2.7.2 COMM=true
// SubDrawFloor (USA 0x1f9c, 3808 bytes) is complete, but registers and some places of instructions differ: 3784 bytes,
// 237 lines, 54 without the registers. The original loads the places in v with lh and all other signed halfwords of the
// scratchpad with lhu and two shifts; sea_draw.c says why the lh are taken for assembly macros of the original.
// What is known:
// - In the second loop the loads of v are between the calculations in an order that gives no wait for a load, but no
//   scheduler crosses them: with one macro for each load, in the order below, the order of the target comes out.
// - The first loop of the target keeps g_SubMapCells in t5 and the address of lightDir in t4, set before both loops. cc1
//   moves them out when the loop has fewer instructions: with "dir" set at the top of the block in both loops, and one
//   asm for the three results of gte_readmac, it did (3808 bytes, but more registers differ). So which GTE macros are
//   one asm, and which are several, decides about this.
// - The target loads w->height again (0x22cc), so the height must not be in a variable that lives over a branch.
// - "do {} while (0)" around parts of a macro solved the rest of sea_draw.c (order and registers); not tried here.
// - FORCE_ADDR, FORCE_MEM, CC1=2.6.3 and the address as a macro in place of w are not better.

#include "../../../src/retail/submar/submar.h"
#include "../../../src/retail/submar/gte.h"

#define gte_ldir_m(x, y, z)                                                                        \
    __asm__ volatile("mtc2 %0,$9; mtc2 %1,$10; mtc2 %2,$11" : : "r"(x), "r"(y), "r"(z))
#define gte_gpf0() __asm__ volatile("nop; nop; .word 0x4B90003D")
// Commands for registers that are ready long ago, and moves that the compiler gives the addresses.
#define gte_nop() __asm__ volatile("nop")
#define gte_rtpt_b() __asm__ volatile(".word 0x4A280030")
#define gte_rtps_b() __asm__ volatile(".word 0x4A180001")
#define gte_nclip_b() __asm__ volatile(".word 0x4B400006")
#define gte_avsz4_b() __asm__ volatile(".word 0x4B68002E")
#define gte_sqr0_b() __asm__ volatile(".word 0x4AA00428")
#define gte_llv1() __asm__ volatile("nop; nop; .word 0x4A4AE012")
#define gte_llv1_b() __asm__ volatile(".word 0x4A4AE012")
#define gte_ldv0_m(v) __asm__ volatile("lwc2 $0,%0; lwc2 $1,%1" : : "m"(((s32*)(v))[0]), "m"(((s32*)(v))[1]))
#define gte_ldv1_m(v) __asm__ volatile("lwc2 $2,%0; lwc2 $3,%1" : : "m"(((s32*)(v))[0]), "m"(((s32*)(v))[1]))
#define gte_ldv2_m(v) __asm__ volatile("lwc2 $4,%0; lwc2 $5,%1" : : "m"(((s32*)(v))[0]), "m"(((s32*)(v))[1]))
#define gte_ldv01_m(v)                                                                             \
    gte_ldv0_m(v);                                                                                 \
    gte_ldv1_m((s32*)(v) + 2)
#define gte_stsxy01_m(xy) __asm__ volatile("swc2 $12,%0; swc2 $13,%1" : "=m"((xy)[0]), "=m"((xy)[1]))
#define gte_stsz12_m(z) __asm__ volatile("swc2 $17,%0; swc2 $18,%1" : "=m"((z)[0]), "=m"((z)[1]))
#define gte_stotz_m(z) __asm__ volatile("swc2 $7,%0" : "=m"(*(z)))
#define gte_stopz_m(z) __asm__ volatile("swc2 $24,%0" : "=m"(*(z)))
#define gte_strgb_m(rgb) __asm__ volatile("swc2 $22,%0" : "=m"(*(u_long*)(rgb)))
#define gte_stsxy3_f4(poly)                                                                        \
    __asm__ volatile("swc2 $12,8(%0); swc2 $13,12(%0); swc2 $14,16(%0)" : : "r"(poly) : "memory")
#define gte_stsxy_f4_3(poly) __asm__ volatile("swc2 $14,20(%0)" : : "r"(poly) : "memory")
#define gte_readflag_b(value) __asm__ volatile("cfc2 %0,$31" : "=r"(value))
#define gte_readopz(value) __asm__ volatile("mfc2 %0,$24; nop" : "=r"(value))
#define gte_readotz(value) __asm__ volatile("mfc2 %0,$7; nop" : "=r"(value))
#define gte_ldbkdir(r, g, b) __asm__ volatile("ctc2 %0,$13; ctc2 %1,$14; ctc2 %2,$15" : : "r"(r), "r"(g), "r"(b))
// The colour of the first light: red, green in the upper half, and blue.
#define gte_ldlight1(r, g, b)                                                                      \
    gte_ctc2(r, 16);                                                                               \
    gte_ctc2(g, 17);                                                                               \
    gte_ctc2(b, 19)

#define gte_lh(value, base, offset) __asm__ volatile("lh %0,%2(%1)" : "=r"(value) : "r"(base), "i"(offset))

// The scratchpad while the sea floor is drawn.
typedef struct {
    /* 0x000 */ SVECTOR v[4];
    /* 0x020 */ u8 unk20[0x20];
    /* 0x040 */ s32 top[2]; // the places of the upper edge on the screen, and their depths
    /* 0x048 */ s32 bottom[2];
    /* 0x050 */ u8 unk50[0x10];
    /* 0x060 */ s32 topZ[2];
    /* 0x068 */ u8 unk68[0x18];
    /* 0x080 */ s32 clip;
    /* 0x084 */ s32 unk84;
    /* 0x088 */ s32 otz;
    /* 0x08C */ u32 code;
    /* 0x090 */ s32 normal[2]; // an SVECTOR
    /* 0x098 */ u8 unk98[0x14];
    /* 0x0AC */ s16 x;
    /* 0x0AE */ s16 z;
    /* 0x0B0 */ SVECTOR lightPos;
    /* 0x0B8 */ SVECTOR lightDir;
    /* 0x0C0 */ CVECTOR lightColor;
    /* 0x0C4 */ s32 lightFar;
    /* 0x0C8 */ s32 lightMinCos;
    /* 0x0CC */ u16 height;
    /* 0x0CE */ u16 hDown;
    /* 0x0D0 */ u16 hLeft;
    /* 0x0D2 */ u16 hRight;
    /* 0x0D4 */ u16 hUp;
    /* 0x0D6 */ u16 wallEnd;
    /* 0x0D8 */ s32 unkD8;
    /* 0x0DC */ u_long* ot;
    /* 0x0E0 */ s32 unkE0;
    /* 0x0E4 */ s16 xMax;
    /* 0x0E6 */ s16 xMin;
    /* 0x0E8 */ s16 zMax;
    /* 0x0EA */ s16 zMin;
    /* 0x0EC */ u8 unkEC[8];
    /* 0x0F4 */ s32 dist;
    /* 0x0F8 */ s32 unkF8;
    /* 0x0FC */ u32 side;
    /* 0x100 */ s32 found;
    /* 0x104 */ u32 colors[17];
} FloorWork;

#define WORD(value) (*(s32*)&(value))

// Draws the sea floor around the player: the squares, and the walls down to lower neighbours. The
// searchlight of the player gives every polygon its colour.
POLY_F4* SubDrawFloor(void) {
    FloorWork* w;
    s32 x;
    s32 z;
    POLY_F4* poly;
    SubMapCell* cell;
    s16 cx;
    s16 cz;
    u16 height;
    s16 z0;
    s16 z1;

    w = (FloorWork*)0x1F800000;
    w->code = 0x2A000000;
    poly = (POLY_F4*)g_SubFloorPrims[g_SubBuffer];
    w->ot = g_SubOt[g_SubBuffer];
    WORD(w->lightPos.vz) = WORD(g_SubLightPos.vz);
    WORD(w->lightDir.vx) = WORD(g_SubLightDir.vx);
    WORD(w->lightDir.vz) = WORD(g_SubLightDir.vz);
    WORD(w->lightColor) = WORD(g_SubLightColor);
    w->lightFar = g_SubLightFar;
    w->lightMinCos = g_SubLightMinCos;
    WORD(w->lightPos.vx) = WORD(g_SubLightPos.vx);
    for (x = 0; x < 17; x++) {
        w->colors[x] = g_SubDepthColors[x];
    }
    w->normal[0] = 0x10000000;
    w->normal[1] = 0;

    cz = (2048 - g_SubPlayer.viewPos.vz) / 64;
    cx = (g_SubPlayer.viewPos.vx + 2048) / 64;
    if ((w->zMax = cz + g_SubWindowZ[1]) >= 64) {
        w->zMax = 63;
    }
    if (w->zMax < 0) {
        w->zMax = 0;
    }
    if ((w->zMin = cz + g_SubWindowZ[0]) >= 64) {
        w->zMin = 63;
    }
    if (w->zMin < 0) {
        w->zMin = 0;
    }
    if ((w->xMax = cx + g_SubWindowX[1]) >= 64) {
        w->xMax = 63;
    }
    if (w->xMax < 0) {
        w->xMax = 0;
    }
    if ((w->xMin = cx + g_SubWindowX[0]) >= 64) {
        w->xMin = 63;
    }
    if (w->xMin < 0) {
        w->xMin = 0;
    }

    {
        s32 b = 0;
        s32 rg = 0;

        gte_ctc2(rg, 13);
        gte_ctc2(rg, 14);
        gte_ctc2(b, 15);
    }
    for (z = w->zMax; z >= w->zMin; z--) {
        z0 = 2048 - z * 64;
        z1 = z0 - 64;
        w->v[0].vz = z0;
        w->v[1].vz = z0;
        w->v[2].vz = z1;
        w->v[3].vz = z1;
        for (x = w->xMax; x >= w->xMin; x--) {
            cell = &g_SubMapCells[z * 64 + x];
            w->height = cell->height;
            if (w->height != cell->floorY) {
                s32 dx;
                s32 dy;
                s32 dz;
                s32 square;
                s32 scale;
                s32 zeros;
                s32 shift;
                s32 t0;
                s32 t1;
                s32 flag;
                s32 otz;
                s32 light;
                s32 cos;
                s32 minCos;
                s32 r;
                s32 g;
                s32 b;
                s32 depth;
                u32 color;
                s16 y0;
                s16 x0;
                s16 x1;
                s32 bits;
                s32 far;
                SVECTOR* dir = &w->lightDir;

                depth = cell->mineY;
                color = w->code | w->colors[depth / 64];
                gte_mtc2(color, 6);
                x0 = x * 64 - 2048;
                y0 = w->height;
                x1 = x * 64 - 1984;
                w->v[0].vx = x0;
                w->v[2].vx = x0;
                w->v[1].vx = x1;
                w->v[3].vx = x1;
                w->v[0].vy = y0;
                w->v[1].vy = y0;
                w->v[2].vy = y0;
                w->v[3].vy = y0;

                gte_lh(dx, w->v, 0);
                gte_lh(dy, w->v, 2);
                gte_lh(dz, w->v, 4);
                dx -= w->lightPos.vx;
                dx += 32;
                dy -= w->lightPos.vy;
                dz -= w->lightPos.vz;
                dz -= 32;
                gte_ldir(dx, dy, dz);
                gte_sqr0();
                gte_nop();
                gte_readmac(square, t0, t1);
                square += t0;
                square += t1;
                gte_mtc2(square, 30);
                gte_ldir(dx, dy, dz);
                gte_readzeros(zeros);
                zeros = (zeros >> 1) << 1;
                shift = (31 - zeros) / 2;
                SUB_ROOT_PLACE(square, zeros)
                scale = g_SubInvSqrt[square - 64];
                gte_mtc2(scale, 8);
                square = (g_SubSqrt[square - 64] << shift) >> 12;
                bits = square;
                w->dist = square;
                if (w->lightFar < bits) {
                    continue;
                }
                square = shift;
                gte_gpf0_b();
                gte_ldv3c(&w->v[0]);
                gte_readmac(dx, dy, dz);
                gte_rtpt_b();
                dx = (dx >> square) & 0xFFFF;
                dx |= (dy >> square) << 16;
                dz = (dz >> square) & 0xFFFF;
                gte_ctc2(dx, 8);
                gte_ctc2(dz, 9);
                gte_readflag_b(flag);
                gte_stsxy3_f4(poly);
                gte_nclip_b();
                if (flag < 0) {
                    continue;
                }
                gte_ldv0_m(&w->v[3]);
                gte_ldv1(&w->lightDir);
                gte_readopz(flag);
                gte_rtps_b();
                if (flag <= 0) {
                    continue;
                }
                gte_ldlight1(0, 0, 0);
                gte_readflag_b(flag);
                gte_stsxy_f4_3(poly);
                if (flag < 0) {
                    continue;
                }
                gte_avsz4_b();
                gte_ldv0_m(w->normal);
                gte_mfc2(otz, 7);
                gte_stotz_m(&w->otz);
                if (otz >= SUB_OT_LENGTH) {
                    continue;
                }
                gte_llv1_b();
                light = 0;
                r = w->lightColor.r;
                b = w->lightColor.b;
                g = w->lightColor.g;
                gte_mfc2(cos, 25);
                minCos = w->lightMinCos;
                if (cos >= minCos) {
                    light = (cos - minCos) * 128 / (4096 - minCos);
                    if (light > 128) {
                        light = 128;
                    }
                    far = w->lightFar;
                    light = g_SubLightFalloff[light] * (far - w->dist) / far;
                }
                if (light > 0) {
                    gte_ldir_m(r, g, b);
                    gte_mtc2(light, 8);
                    gte_gpf0();
                    gte_nop();
                    gte_readmac(r, g, b);
                    r >>= 8;
                    g = g >> 8 << 16;
                    b >>= 8;
                    gte_ldlight1(r, g, b);
                }
                gte_nop();
                gte_nccs();
                {
                    u_long* entry;

                    entry = &w->ot[w->otz];
                    poly->tag = SUB_ADDR(*entry) | 0x5000000;
                    *entry = SUB_ADDR(poly);
                    poly++;
                }
                gte_strgb_m(&poly[-1].r0);
            }
        }
    }

    for (z = w->zMax; z >= w->zMin; z--) {
        w->z = 2048 - z * 64;
        for (x = w->xMax; x >= w->xMin; x--) {
            s32 zero = 0;
            u16 edge;
            s16 x0;
            s16 x1;
            s16 z0;
            s16 z1;

            cell = &g_SubMapCells[z * 64 + x];
            WORD(w->height) = WORD(cell->height);
            WORD(w->hLeft) = WORD(cell->hLeft);
            WORD(w->hUp) = WORD(cell->hUp);
            w->height = cell->height;
            if (w->height == cell->floorY) {
                continue;
            }
            {
                u32 color;

                color = w->code | w->colors[cell->mineY >> 6];
                gte_mtc2(color, 6);
            }
            gte_ldbkdir(zero, zero, zero);
            w->x = x * 64 - 2048;
            w->side = 0;
            do {
                u32 y;
                u32 step;

                w->found = 0;
                switch (w->side++) {
                    case 0:
                        edge = w->hDown;
                        if (w->height < edge) {
                            w->wallEnd = edge;
                            w->normal[0] = 0;
                            w->normal[1] = 0x1000;
                            w->found = 1;
                            x0 = w->x;
                            x1 = x0 + 64;
                            z1 = w->z - 64;
                            w->v[0].vx = x0;
                            w->v[2].vx = x0;
                            w->v[1].vx = x1;
                            w->v[3].vx = x1;
                            w->v[0].vz = z1;
                            w->v[1].vz = z1;
                            w->v[2].vz = z1;
                            w->v[3].vz = z1;
                        }
                        break;
                    case 1:
                        edge = w->hUp;
                        if (w->height < edge) {
                            w->wallEnd = edge;
                            w->normal[0] = 0;
                            w->normal[1] = 0xF000;
                            w->found = 1;
                            x0 = w->x;
                            z0 = w->z;
                            x1 = x0 + 64;
                            w->v[1].vx = x0;
                            w->v[3].vx = x0;
                            w->v[0].vx = x1;
                            w->v[2].vx = x1;
                            w->v[0].vz = z0;
                            w->v[1].vz = z0;
                            w->v[2].vz = z0;
                            w->v[3].vz = z0;
                        }
                        break;
                    case 2:
                        edge = w->hLeft;
                        if (w->height < edge) {
                            w->wallEnd = edge;
                            w->normal[0] = 0x1000;
                            w->normal[1] = 0;
                            w->found = 1;
                            z0 = w->z;
                            x0 = w->x;
                            z1 = z0 - 64;
                            w->v[0].vx = x0;
                            w->v[1].vx = x0;
                            w->v[2].vx = x0;
                            w->v[3].vx = x0;
                            w->v[0].vz = z0;
                            w->v[2].vz = z0;
                            w->v[1].vz = z1;
                            w->v[3].vz = z1;
                        }
                        break;
                    case 3:
                        edge = w->hRight;
                        if (w->height < edge) {
                            w->wallEnd = edge;
                            w->normal[0] = 0xF000;
                            w->normal[1] = 0;
                            w->found = 1;
                            x1 = w->x + 64;
                            z0 = w->z;
                            z1 = z0 - 64;
                            w->v[0].vx = x1;
                            w->v[1].vx = x1;
                            w->v[2].vx = x1;
                            w->v[3].vx = x1;
                            w->v[1].vz = z0;
                            w->v[3].vz = z0;
                            w->v[0].vz = z1;
                            w->v[2].vz = z1;
                        }
                        break;
                }
                if (!w->found) {
                    continue;
                }

                // The wall is drawn in pieces that end where the height is a multiple of 64.
                y = w->height;
                w->v[0].vy = y;
                w->v[1].vy = y;
                gte_ldv01_m(w);
                gte_rtpt();
                step = 64 - (y & 63);
                if (w->wallEnd < y + step) {
                    step = w->wallEnd - y;
                }
                w->v[2].vy = y;
                w->v[0].vy = y + step;
                w->v[1].vy = y + step;
                gte_stsxy01_m(w->top);
                gte_stsz12_m(w->topZ);
                do {
                    s32 dx;
                    s32 dy;
                    s32 dz;
                    s32 square;
                    s32 scale;
                    s32 zeros;
                    s32 shift;
                    s32 t0;
                    s32 t1;
                    s32 flag;
                    s32 otz;
                    s32 light;
                    s32 cos;
                    s32 minCos;
                    s32 r;
                    s32 g;
                    s32 b;
                    SVECTOR* dir = &w->lightDir;

                    {
                        s32 end;

                        // The middle of the piece
                        gte_lh(dx, w->v, 0);
                        gte_lh(end, w->v, 0x08);
                        gte_lh(dy, w->v, 2);
                        dx += end;
                        gte_lh(end, w->v, 0x12);
                        dx /= 2;
                        gte_lh(dz, w->v, 4);
                        dy += end;
                        gte_lh(end, w->v, 0x0C);
                        dy /= 2;
                        dz += end;
                        dz /= 2;
                    }
                    dx -= w->lightPos.vx;
                    dy -= w->lightPos.vy;
                    dz -= w->lightPos.vz;
                    gte_ldir(dx, dy, dz);
                    gte_ldv0_m(&w->v[0]);
                    gte_sqr0_b();
                    gte_ldv1_m(&w->v[1]);
                    gte_ldv2_m(&w->v[1]);
                    gte_nop();
                    gte_readmac(square, t0, t1);
                    square += t0;
                    square += t1;
                    gte_mtc2(square, 30);
                    gte_ldir(dx, dy, dz);
                    gte_readzeros(zeros);
                            zeros = (zeros >> 1) << 1;
                    shift = (31 - zeros) / 2;
                    SUB_ROOT_PLACE(square, zeros)
                    scale = g_SubInvSqrt[square - 64];
                    gte_mtc2(scale, 8);
                    gte_gpf0();
                    square = (g_SubSqrt[square - 64] << shift) >> 12;
                    if (w->lightFar < (w->dist = square)) {
                        y += step;
                        step = w->wallEnd - y;
                        if (step > 64) {
                            step = 64;
                        }
                        continue;
                    }
                    gte_readmac(dx, dy, dz);
                    gte_rtpt_b();
                    dx = (dx >> shift) & 0xFFFF;
                    dx |= (dy >> shift) << 16;
                    dz = (dz >> shift) & 0xFFFF;
                    gte_ctc2(dx, 8);
                    gte_ctc2(dz, 9);
                    y += step;
                    t0 = w->topZ[0];
                    t1 = w->topZ[1];
                    step = w->wallEnd - y;
                    if (step > 64) {
                        step = 64;
                    }
                    w->v[2].vy = y;
                    w->v[0].vy = y + step;
                    w->v[1].vy = y + step;
                    gte_readflag_b(flag);
                    gte_stsxy01_m(w->bottom);
                    gte_mtc2(t0, 16);
                    gte_mtc2(t1, 19);
                    gte_stsz12_m(w->topZ);
                    gte_avsz4_b();
                    t0 = w->top[0];
                    t1 = w->top[1];
                    w->top[0] = w->bottom[0];
                    w->top[1] = w->bottom[1];
                    if (flag < 0) {
                        continue;
                    }
                    gte_mtc2(t0, 14);
                    gte_readotz(otz);
                    if (otz >= SUB_OT_LENGTH) {
                        continue;
                    }
                    w->otz = otz;
                    gte_nclip_b();
                    WORD(poly->x0) = t0;
                    WORD(poly->x1) = t1;
                    WORD(poly->x2) = w->bottom[0];
                    WORD(poly->x3) = w->bottom[1];
                    gte_stopz_m(&w->clip);
                    gte_mtc2(t1, 15);
                    gte_nclip();
                    gte_nop();
                    gte_ldv1(dir);
                    gte_readopz(flag);
                    if (w->clip >= 0 && flag <= 0) {
                        continue;
                    }
                    light = 0;
                    gte_llv1();
                    r = w->lightColor.r;
                    b = w->lightColor.b;
                    g = w->lightColor.g;
                    gte_ldv0_m(w->normal);
                    gte_ldlight1(0, 0, 0);
                    gte_mfc2(cos, 25);
                    minCos = w->lightMinCos;
                    if (cos >= minCos) {
                        light = (cos - minCos) * 128 / (4096 - minCos);
                        if (light > 128) {
                            light = 128;
                        }
                        light = g_SubLightFalloff[light] * (g_SubLightFar - w->dist) / w->lightFar;
                    }
                    if (light > 0) {
                        gte_ldir_m(r, g, b);
                        gte_mtc2(light, 8);
                        gte_gpf0();
                        gte_readmac(r, g, b);
                        r >>= 8;
                        g = g >> 8 << 16;
                        b >>= 8;
                        gte_ldlight1(r, g, b);
                    }
                    gte_nccs();
                    {
                        u_long* entry;

                        entry = &w->ot[w->otz];
                        poly->tag = SUB_ADDR(*entry) | 0x5000000;
                        *entry = SUB_ADDR(poly);
                        poly++;
                    }
                    gte_strgb_m(&poly[-1].r0);
                } while (y < w->wallEnd);
            } while (w->side < 4);
        }
    }
    return poly;
}
