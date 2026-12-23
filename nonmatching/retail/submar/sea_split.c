//! PSYQ=3.3 CC1=2.7.2 COMM=true FORCE_ADDR=true

// WIP, only for JP: SubSeaSplit at 0xc434 (1612 bytes), which the later versions replaced by the three functions of
// sea_cut.c. It splits a triangle of the sea floor in four, again and again, until it is small enough to be drawn.
// NONMATCHING: it matches only with variables pinned to registers.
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
#define WORD(c, n) (((u32*)(c))[n])
#define COPY_PLAIN(to, from) a = WORD(from, 0); b = WORD(from, 1); c = WORD(from, 2); WORD(to, 0) = a; WORD(to, 1) = b; WORD(to, 2) = c
#define COPY(to, from) do { a = WORD(from, 0); b = WORD(from, 1); c = WORD(from, 2); WORD(to, 0) = a; WORD(to, 1) = b; WORD(to, 2) = c; } while (0)
#define gte_ldv3s(v) __asm__ volatile("lwc2 $0,0(%0); lwc2 $1,4(%0); lwc2 $2,12(%0); lwc2 $3,16(%0); lwc2 $4,24(%0); lwc2 $5,28(%0)" : : "r"(v))
#define BEGIN() work->corners = q; work->level++; SubSeaSplit()
#define END() q = work->corners; p = q - 3; work->corners = p; work->level--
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

void SubSeaSplit(void) {
    register SeaCorner* p __asm__("$9");
    register SeaCorner* q __asm__("$10");
    register s32 a __asm__("$12");
    register s32 b __asm__("$13");
    register s32 c __asm__("$14");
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
    s32 m;
    s32 n;
    SplitWork* work = WORK;

    p = WORK->corners;
    gte_ldv3s(p);
    gte_rtpt();
    __asm__ volatile("nop");
    {
        POLY_G3* poly = WORK->poly;
        u32 color0 = WORK->code | WORD(&p[0], 2);
        u32 color1 = WORD(&p[1], 2);
        *(u_long*)&poly->r0 = color0;
        color0 = WORD(&p[2], 2);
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

        a = p[0].x;
        b = p[0].y;
        c = p[0].z;
        color = WORD(&p[0], 2);
        x1 = a + p[1].x;
        y1 = b + p[1].y;
        z1 = c + p[1].z;
        x2 = a + p[2].x;
        y2 = b + p[2].y;
        z2 = c + p[2].z;
        p[3].x = a;
        p[3].y = b;
        p[3].z = c;
        WORD(&p[3], 2) = color;
        a = p[0].r;
        b = p[0].g;
        c = p[0].b;
        x1 /= 2;
        y1 /= 2;
        z1 /= 2;
        x2 /= 2;
        y2 /= 2;
        z2 /= 2;
        p[4].x = x1;
        p[4].y = y1;
        p[4].z = z1;
        p[5].x = x2;
        p[5].y = y2;
        p[5].z = z2;
        color = (a + p[1].r) / 2;
        color |= ((b + p[1].g) / 2) << 8;
        color |= ((c + p[1].b) / 2) << 16;
        WORD(&p[4], 2) = color;
        a = (a + p[2].r) / 2;
        color = a;
        b = (b + p[2].g) / 2;
        color |= b << 8;
        c = (c + p[2].b) / 2;
        color |= c << 16;
        WORD(&p[5], 2) = color;
        q = p + 3;
        work->level++;
        work->corners = q;
        SubSeaSplit();
        END();

        COPY(&q[0], &q[1]);
        do { q[1].x = (p[1].x + p[2].x) / 2; } while (0);
        do { q[1].y = (p[1].y + p[2].y) / 2; } while (0);
        do { q[1].z = (p[1].z + p[2].z) / 2; } while (0);
        a = (u32)(p[1].r + p[2].r) >> 1;
        a |= ((p[1].g + p[2].g) >> 1) << 8;
        a |= ((p[1].b + p[2].b) >> 1) << 16;
        WORD(&q[1], 2) = a;
        BEGIN();
        END();

        COPY(&q[2], &q[1]);
        COPY_PLAIN(&q[1], &p[1]);
        BEGIN();
        END();

        do {
        s32 k;
        s32 l;
        q[0].x = (p[2].x + p[0].x) / 2;
        l = p[0].y;
        q[0].y = (p[2].y + l) / 2;
        } while (0);
        do {
        q[0].z = (p[2].z + p[0].z) / 2;
        a = WORD(&q[2], 0);
        } while (0);
        do {
        q[0].r = (p[2].r + p[0].r) >> 1;
        b = WORD(&q[2], 1);
        } while (0);
        do {
        q[0].g = (p[2].g + p[0].g) >> 1;
        c = WORD(&q[2], 2);
        } while (0);
        do {
        q[0].b = (p[2].b + p[0].b) >> 1;
        q[0].code = 0;
        WORD(&q[1], 0) = a;
        WORD(&q[1], 1) = b;
        WORD(&q[1], 2) = c;
        } while (0);
        COPY_PLAIN(&q[2], &p[2]);
        BEGIN();
        p = work->corners;
        p -= 3;
        work->corners = p;
        work->level--;
    }
}
