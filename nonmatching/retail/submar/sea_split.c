//! PSYQ=3.3 CC1=2.7.2 COMM=true FORCE_ADDR=true

// NONMATCHING without fixed registers: SubSeaSplit, 1612 bytes, only in JP at 0xc434; the other 7 versions have the
// three functions of sea_cut.c instead. No instruction differs, but only with part, x, y, z and color fixed to t2 and
// t4 to t7. Without the five pins 178 lines differ (41 without the registers) and 4 bytes are too many (1616);
// without one of them 26 to 85 lines differ.
//
// Why other types, helpers or orders of statements will hardly replace the pins, from the dumps of cc1 2.7.2 (-da):
// - Local and global allocation give a variable the lowest register that is free during its life. A higher one needs
//   something alive in each lower one, or a preference for it, which comes only from another real register. The .greg
//   dumps list no reload that could have moved a variable, and no preference for t2 to t7.
// - t3 is nowhere in the function, and t2 only from the first "part" on. So where the sums of the first block fill
//   v0 to t1, x, y, z and color would begin at t2, and that is what the form without pins does (t2 to t5).
// - During the life of part nothing is in a1 to a3 and t0 (the sums are stored before), so it would get a1.
// - x / 2 has a variable of the compiler for x + (x >> 31). It lives in one block, so the local allocation places it
//   before x, in v0 or v1. The original has it in the register of x: that was already a real one at that time.
// With the pins, plain C gives all bytes: single sums or in pairs, x1 /= 2 or the division in the store.
//
// Tried without the pins, 90 forms of the first block one after the other (sums one by one, in pairs, through
// variables for the loads, x1 += x; halves by /, /= or shifts; colours in one expression, in parts, by shifts; part
// early or late): at best 171 lines, or 26 without the registers. With only x to color fixed and part set early, just
// the register of part is wrong (a1). With part fixed and an empty asm that holds t3: 116. Before that: struct
// assignments (v0, v1, a0), own variables for the loads, clobbers.
// SubRotPlayer has t4 to t6 in the same way (41 lines without its pins). Its JP version needs none because the code is
// another one: there t4 to t6 are only inside the asm macros, and all else is in v0 to t0.
#include "../../../src/retail/submar/sea.h"

#define WORD(value) (*(u32*)&(value))
// Red, green or blue of a corner; 3 is the byte that a primitive has for its command.
#define RGB(corner, n) (((u8*)&(corner).color)[n])

// Three corners in a row for the next command.
#define gte_ldcorners(corners)                                                                     \
    __asm__ volatile("lwc2 $0,0(%0); lwc2 $1,4(%0); lwc2 $2,12(%0);"                               \
                     "lwc2 $3,16(%0); lwc2 $4,24(%0); lwc2 $5,28(%0)" : : "r"(corners))

// Moves a corner by words. All loads come before the stores, as the loop shows the scheduler.
#define LOAD_CORNER(from)                                                                          \
    do {                                                                                           \
        x = WORD((from).x);                                                                        \
        y = WORD((from).z);                                                                        \
        z = (from).color;                                                                          \
    } while (0)
#define STORE_CORNER(to)                                                                           \
    WORD((to).x) = x;                                                                              \
    WORD((to).z) = y;                                                                              \
    (to).color = z
#define COPY_CORNER(to, from)                                                                      \
    LOAD_CORNER(from);                                                                             \
    STORE_CORNER(to)

// The middle of two coordinates. The loops of these three macros keep the scheduler from mixing the steps.
#define MIDDLE(to, a, b)                                                                           \
    do {                                                                                           \
        (to) = ((a) + (b)) / 2;                                                                    \
    } while (0)
// The same, and the load of a word that goes from corner 2 to corner 1 of the next triangle; then the same for a part
// of the colour.
#define MIDDLE_LOAD(to, a, b, word, from)                                                          \
    do {                                                                                           \
        (to) = ((a) + (b)) / 2;                                                                    \
        word = (from);                                                                             \
    } while (0)
#define MIX_LOAD(to, a, b, word, from)                                                             \
    do {                                                                                           \
        (to) = ((a) + (b)) >> 1;                                                                   \
        word = (from);                                                                             \
    } while (0)

// The smallest and the largest of three coordinates on the screen.
#define SET_RANGE(coordinate)                                                                      \
    min = coordinate(xy0);                                                                         \
    max = min;                                                                                     \
    value = coordinate(xy1);                                                                       \
    if (max < value) {                                                                             \
        max = value;                                                                               \
    }                                                                                              \
    if (value < min) {                                                                             \
        min = value;                                                                               \
    }                                                                                              \
    value = coordinate(xy2);                                                                       \
    if (max < value) {                                                                             \
        max = value;                                                                               \
    }                                                                                              \
    if (value < min) {                                                                             \
        min = value;                                                                               \
    }
#define SCREEN_X(xy) ((s16)(xy))
#define SCREEN_Y(xy) ((xy) >> 16)

// Splits the triangle "part". The function leaves the pointer in the scratchpad as it was, and the triangle that is
// being split stands in front of it.
#define SPLIT_PART()                                                                               \
    work->corner = part;                                                                           \
    work->level++;                                                                                 \
    SubSeaSplit()
#define END_PART()                                                                                 \
    part = work->corner;                                                                           \
    whole = part - 3;                                                                              \
    work->corner = whole;                                                                          \
    work->level--

static inline void DrawCorners(SeaWork* work) {
    POLY_G3* poly = work->poly;
    u32 xy0 = work->xy[0];
    u32 xy1 = work->xy[1];
    u_long* entry;

    WORD(poly->x0) = xy0;
    xy0 = work->xy[2];
    WORD(poly->x1) = xy1;
    WORD(poly->x2) = xy0;
    entry = &work->ot[work->otz];
    ADD_POLY(entry, poly);
}

// Draws the triangle at SeaWork.corner, or splits it in four if it is too large for the GPU or too near for the GTE.
// The corners of the four go one after the other behind those of the triangle, so the array is a stack.
void SubSeaSplit(void) {
    SeaPoint* whole;
    register SeaPoint* part __asm__("$10");
    register s32 x __asm__("$12");
    register s32 y __asm__("$13");
    register s32 z __asm__("$14");
    register s32 color __asm__("$15");
    s32 flag;
    s32 far;
    s32 z1;
    s32 z2;
    s32 xy0;
    s32 xy1;
    s32 xy2;
    s32 min;
    s32 max;
    s32 value;
    SeaWork* work = SEA_WORK;

    whole = SEA_WORK->corner;
    gte_ldcorners(whole);
    gte_rtpt();
    gte_nop();
    {
        POLY_G3* poly = SEA_WORK->poly;
        u32 color0 = SEA_WORK->code | whole[0].color;
        u32 color1 = whole[1].color;

        WORD(poly->r0) = color0;
        color0 = whole[2].color;
        WORD(poly->r1) = color1;
        WORD(poly->r2) = color0;
    }
    gte_readsz_b(far, z1, z2);
    if (far < SEA_WORK->near && z1 < SEA_WORK->near && z2 < SEA_WORK->near) {
        return;
    }
    MAX_DEPTH(far, z1, z2);
    far >>= 2;
    work->otz = far;
    if (far >= SUB_OT_LENGTH) {
        return;
    }
    gte_readsxy_b(xy0, xy1, xy2);
    work->xy[0] = xy0;
    work->xy[1] = xy1;
    work->xy[2] = xy2;
    SET_RANGE(SCREEN_Y);
    if (min > 120 || max < -120) {
        return;
    }
    work->minY = min;
    work->maxY = max;
    SET_RANGE(SCREEN_X);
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
        DrawCorners(work);
    } else if (flag >= 0 && work->maxX - work->minX < 511 && work->maxY - work->minY < 255) {
        DrawCorners(work);
    } else {
        s32 x01;
        s32 y01;
        s32 z01;
        s32 x02;
        s32 y02;
        s32 z02;
        s32 first;

        // Corner 0 with the middles of the sides 0-1 and 0-2.
        x = whole[0].x;
        y = whole[0].y;
        z = whole[0].z;
        color = whole[0].color;
        x01 = x + whole[1].x;
        y01 = y + whole[1].y;
        z01 = z + whole[1].z;
        x02 = x + whole[2].x;
        y02 = y + whole[2].y;
        z02 = z + whole[2].z;
        whole[3].x = x;
        whole[3].y = y;
        whole[3].z = z;
        whole[3].color = color;
        x = RGB(whole[0], 0);
        y = RGB(whole[0], 1);
        z = RGB(whole[0], 2);
        whole[4].x = x01 / 2;
        whole[4].y = y01 / 2;
        whole[4].z = z01 / 2;
        whole[5].x = x02 / 2;
        whole[5].y = y02 / 2;
        whole[5].z = z02 / 2;
        color = (x + RGB(whole[1], 0)) / 2;
        color |= ((y + RGB(whole[1], 1)) / 2) << 8;
        color |= ((z + RGB(whole[1], 2)) / 2) << 16;
        whole[4].color = color;
        x = (x + RGB(whole[2], 0)) / 2;
        color = x;
        y = (y + RGB(whole[2], 1)) / 2;
        color |= y << 8;
        z = (z + RGB(whole[2], 2)) / 2;
        color |= z << 16;
        whole[5].color = color;
        part = whole + 3;
        work->level++;
        work->corner = part;
        SubSeaSplit();
        END_PART();

        // The three middles.
        COPY_CORNER(part[0], part[1]);
        MIDDLE(part[1].x, whole[1].x, whole[2].x);
        MIDDLE(part[1].y, whole[1].y, whole[2].y);
        MIDDLE(part[1].z, whole[1].z, whole[2].z);
        x = (u32)(RGB(whole[1], 0) + RGB(whole[2], 0)) >> 1;
        x |= ((RGB(whole[1], 1) + RGB(whole[2], 1)) >> 1) << 8;
        x |= ((RGB(whole[1], 2) + RGB(whole[2], 2)) >> 1) << 16;
        part[1].color = x;
        SPLIT_PART();
        END_PART();

        // Corner 1.
        COPY_CORNER(part[2], part[1]);
        COPY_CORNER(part[1], whole[1]);
        SPLIT_PART();
        END_PART();

        // Corner 2.
        part[0].x = (whole[2].x + whole[0].x) / 2;
        first = whole[0].y;
        part[0].y = (whole[2].y + first) / 2;
        MIDDLE_LOAD(part[0].z, whole[2].z, whole[0].z, x, WORD(part[2].x));
        MIX_LOAD(RGB(part[0], 0), RGB(whole[2], 0), RGB(whole[0], 0), y, WORD(part[2].z));
        MIX_LOAD(RGB(part[0], 1), RGB(whole[2], 1), RGB(whole[0], 1), z, part[2].color);
        RGB(part[0], 2) = (RGB(whole[2], 2) + RGB(whole[0], 2)) >> 1;
        RGB(part[0], 3) = 0;
        STORE_CORNER(part[1]);
        COPY_CORNER(part[2], whole[2]);
        SPLIT_PART();
        whole = work->corner;
        whole -= 3;
        work->corner = whole;
        work->level--;
    }
}
