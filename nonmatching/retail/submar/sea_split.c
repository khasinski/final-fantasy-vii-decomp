//! PSYQ=3.3 CC1=2.7.2 COMM=true FORCE_ADDR=true

// NONMATCHING, only for JP: SubSeaSplit at 0xc434 (1612 bytes), which the later versions replaced by the three
// functions of sea_cut.c. It splits a triangle of the sea floor in four, again and again, until it is small enough to
// be drawn.
// All bytes agree, but only with part, x, y, z and color fixed to t2 and t4 to t7. Every single one is needed.
// What the dumps of the compiler say (-da: .combine, .sched, .lreg, .greg), and why these five look fixed by hand in
// the original too, like t4 to t6 in SubLengthXZ (aim.h) and in the later SubRotPlayer (player_rot.c):
// - x /= 2 makes a new variable of the compiler for x + (x >> 31). It lives in one block, so the local allocation
//   places it, before the global one places x. It takes the lowest free register, or that of a neighbour that is
//   already a real register. The original has it in t4, t5, t6 and t7 while v0, v1 and a0 are free: x, y, z and color
//   were real registers at that time. If one is free, 5 to 28 instructions change, not only the registers. "x +=
//   (u32)x >> 31; x >>= 1" gives the same registers for both, but then x, y and z go before "whole" and take t1.
// - whole[1].x and the sum with x have different registers (v0, a2) for the same reason. With a variable x the local
//   allocation joins the two, and the order of the loads changes.
// - part has the most uses for its life (109 in 133 instructions; whole 47 in 199) and is always placed first. Where
//   it lives only v0, v1 and a0 are taken, so it gets a1. t2 needs a1 to a3, t0 and t1 taken by others at that place.
//   "part = whole + 3" before the first use of the corners saves the 4 bytes too many without its pin, but not a1. The
//   scheduler moves it behind the sums, so that it does not meet them, even from the start of the block; before the
//   block it stays there as an instruction too early.
// - No variable is placed in t3, and .greg lists no reload in the forms without pins that could have moved one away
//   from it.
// - Tried without success: own variables for the loads, x1 to z2 as common variables, clobbers of t4 to t7 (cc1 counts
//   them as used anyway), struct assignments (v0, v1, a0).
// Without the pins 177 lines differ (39 without the registers), with the same length if part is set early.
#include "../../../src/retail/submar/sea.h"

typedef struct {
    s16 x;
    s16 y;
    s16 z;
    s16 pad6;
    u8 r;
    u8 g;
    u8 b;
    u8 code;
} SeaCorner;

typedef struct {
    s16 x0, x1, z0, z1;
    u32 lineColor;
    u32 code;
    s32 flag;
    s32 pad14[3];
    s32 xy[3];
    s32 pad2C[5];
    u_long* ot;
    POLY_G3* poly;
    LINE_F3* line;
    s32 otz;
    s32 maxX;
    s32 minX;
    s32 maxY;
    s32 minY;
    s32 maxLevel;
    s32 level;
    s32 near;
    SeaCorner* corners;
} SplitWork;

#define WORK ((SplitWork*)0x1F800000)
#define WORD(corner, n) (((u32*)(corner))[n])
// A corner moves by words.
#define LOAD_CORNER(from)                                           \
    do {                                                            \
        x = WORD(from, 0);                                          \
        y = WORD(from, 1);                                          \
        z = WORD(from, 2);                                          \
    } while (0)
#define STORE_CORNER(to)                                            \
    WORD(to, 0) = x;                                                \
    WORD(to, 1) = y;                                                \
    WORD(to, 2) = z
#define COPY(to, from)                                              \
    LOAD_CORNER(from);                                              \
    STORE_CORNER(to)
#define gte_ldv3s(v)                                                \
    __asm__ volatile("lwc2 $0,0(%0); lwc2 $1,4(%0); lwc2 $2,12(%0);" \
                     "lwc2 $3,16(%0); lwc2 $4,24(%0); lwc2 $5,28(%0)" : : "r"(v))
#define BEGIN() work->corners = part; work->level++; SubSeaSplit()
#define END() part = work->corners; whole = part - 3; work->corners = whole; work->level--
#define DRAW()                                                      \
    {                                                               \
        POLY_G3* poly = work->poly;                                 \
        u_long* entry;                                              \
        u_long xyA = work->xy[0];                                   \
        u_long xyB = work->xy[1];                                   \
        *(u_long*)&poly->x0 = xyA;                                  \
        xyA = work->xy[2];                                          \
        *(u_long*)&poly->x1 = xyB;                                  \
        *(u_long*)&poly->x2 = xyA;                                  \
        entry = &work->ot[work->otz];                               \
        *(u_long*)poly = SUB_ADDR(*entry) | 0x06000000;             \
        *entry = SUB_ADDR(poly);                                    \
        poly++;                                                     \
        work->poly = poly;                                          \
    }

// The middle of two corners: a coordinate or a part of the colour.
#define MIDDLE(to, a, b, axis)                                      \
    do {                                                            \
        (to).axis = ((a).axis + (b).axis) / 2;                      \
    } while (0)
// The same with the load of a word that goes to another corner.
#define MIDDLE_LOAD(to, a, b, axis, word, from, n)                  \
    do {                                                            \
        (to).axis = ((a).axis + (b).axis) / 2;                      \
        word = WORD(from, n);                                       \
    } while (0)
#define MIX_LOAD(to, a, b, part, word, from, n)                     \
    do {                                                            \
        (to).part = ((a).part + (b).part) >> 1;                     \
        word = WORD(from, n);                                       \
    } while (0)
void SubSeaSplit(void) {
    SeaCorner* whole;
    register SeaCorner* part __asm__("$10");
    register s32 x __asm__("$12");
    register s32 y __asm__("$13");
    register s32 z __asm__("$14");
    register s32 color __asm__("$15");
    s32 flag;
    s32 z0;
    s32 z1;
    s32 z2;
    s32 xy0;
    s32 xy1;
    s32 xy2;
    s32 min;
    s32 max;
    s32 v;
    SplitWork* work = WORK;

    whole = WORK->corners;
    gte_ldv3s(whole);
    gte_rtpt();
    __asm__ volatile("nop");
    {
        POLY_G3* poly = WORK->poly;
        u32 color0 = WORK->code | WORD(&whole[0], 2);
        u32 color1 = WORD(&whole[1], 2);
        *(u_long*)&poly->r0 = color0;
        color0 = WORD(&whole[2], 2);
        *(u_long*)&poly->r1 = color1;
        *(u_long*)&poly->r2 = color0;
    }
    gte_readsz_b(z0, z1, z2);
    if (z0 < WORK->near && z1 < WORK->near && z2 < WORK->near) {
        return;
    }
    MAX_DEPTH(z0, z1, z2);
    z0 >>= 2;
    work->otz = z0;
    if (z0 >= SUB_OT_LENGTH) {
        return;
    }
    gte_readsxy_b(xy0, xy1, xy2);
    work->xy[0] = xy0;
    work->xy[1] = xy1;
    work->xy[2] = xy2;
#define RANGE(part)                                                 \
    min = part(xy0);                                                \
    max = min;                                                      \
    v = part(xy1);                                                  \
    if (max < v) max = v;                                           \
    if (v < min) min = v;                                           \
    v = part(xy2);                                                  \
    if (max < v) max = v;                                           \
    if (v < min) min = v
#define HIGH(x) ((x) >> 16)
#define LOW(x) ((s16)(x))
    RANGE(HIGH);
    if (min > 120 || max < -120) {
        return;
    }
    work->minY = min;
    work->maxY = max;
    RANGE(LOW);
    if (min > 160 || max < -160) {
        return;
    }
    work->maxX = max;
    work->minX = min;
    gte_readflag_b(flag);
    if (work->level >= work->maxLevel) {
        if (flag < 0) {
            return;
        }
        DRAW();
    } else if (flag >= 0 && work->maxX - work->minX < 511 && work->maxY - work->minY < 255) {
        DRAW();
    } else {
        s32 x1, y1, z1, x2, y2, z2;
        s32 y0;

        x = whole[0].x;
        y = whole[0].y;
        z = whole[0].z;
        color = WORD(&whole[0], 2);
        x1 = x + whole[1].x;
        y1 = y + whole[1].y;
        z1 = z + whole[1].z;
        x2 = x + whole[2].x;
        y2 = y + whole[2].y;
        z2 = z + whole[2].z;
        whole[3].x = x;
        whole[3].y = y;
        whole[3].z = z;
        WORD(&whole[3], 2) = color;
        x = whole[0].r;
        y = whole[0].g;
        z = whole[0].b;
        x1 /= 2;
        y1 /= 2;
        z1 /= 2;
        x2 /= 2;
        y2 /= 2;
        z2 /= 2;
        whole[4].x = x1;
        whole[4].y = y1;
        whole[4].z = z1;
        whole[5].x = x2;
        whole[5].y = y2;
        whole[5].z = z2;
        color = (x + whole[1].r) / 2;
        color |= ((y + whole[1].g) / 2) << 8;
        color |= ((z + whole[1].b) / 2) << 16;
        WORD(&whole[4], 2) = color;
        x = (x + whole[2].r) / 2;
        color = x;
        y = (y + whole[2].g) / 2;
        color |= y << 8;
        z = (z + whole[2].b) / 2;
        color |= z << 16;
        WORD(&whole[5], 2) = color;
        part = whole + 3;
        work->level++;
        work->corners = part;
        SubSeaSplit();
        END();

        COPY(&part[0], &part[1]);
        MIDDLE(part[1], whole[1], whole[2], x);
        MIDDLE(part[1], whole[1], whole[2], y);
        MIDDLE(part[1], whole[1], whole[2], z);
        x = (u32)(whole[1].r + whole[2].r) >> 1;
        x |= ((whole[1].g + whole[2].g) >> 1) << 8;
        x |= ((whole[1].b + whole[2].b) >> 1) << 16;
        WORD(&part[1], 2) = x;
        BEGIN();
        END();

        COPY(&part[2], &part[1]);
        COPY(&part[1], &whole[1]);
        BEGIN();
        END();

        part[0].x = (whole[2].x + whole[0].x) / 2;
        y0 = whole[0].y;
        part[0].y = (whole[2].y + y0) / 2;
        MIDDLE_LOAD(part[0], whole[2], whole[0], z, x, &part[2], 0);
        MIX_LOAD(part[0], whole[2], whole[0], r, y, &part[2], 1);
        MIX_LOAD(part[0], whole[2], whole[0], g, z, &part[2], 2);
        part[0].b = (whole[2].b + whole[0].b) >> 1;
        part[0].code = 0;
        STORE_CORNER(&part[1]);
        COPY(&part[2], &whole[2]);
        BEGIN();
        whole = work->corners;
        whole -= 3;
        work->corners = whole;
        work->level--;
    }
}
