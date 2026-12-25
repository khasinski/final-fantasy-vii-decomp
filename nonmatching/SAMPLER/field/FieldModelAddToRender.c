#include "common.h"

// NON-MATCHING: 34 differences. The demo has blez/nop/j/nop in place of each of
// the 8 bgtz here, and saves s6 before s7. Same behaviour in emulation.
// Sampler field FieldModelAddToRender: the demo's FieldModelAddToRender - projects the
// vertices of one model part to the scratchpad (0x1F800008: {sxy, sz} each) and
// links the packets of its visible polygons into the ordering table.
// Every GTE macro is one instruction, as in PsyQ's inline_c.h.
#define func_800A6B38_mtc2(v, n) __asm__ volatile("mtc2 %0,$" #n : : "r"(v))
#define func_800A6B38_mfc2(v, n) __asm__ volatile("mfc2 %0,$" #n : "=r"(v))
#define func_800A6B38_lwc2(n, o, p) __asm__ volatile("lwc2 $" #n "," #o "(%0)" : : "r"(p))
#define func_800A6B38_swc2(n, o, p) __asm__ volatile("swc2 $" #n "," #o "(%0)" : : "r"(p) : "memory")
#define func_800A6B38_move(d, s) __asm__ volatile("move %0,%1" : "=r"(d) : "r"(s))
#define func_800A6B38_nop() __asm__ volatile("nop")
#define func_800A6B38_rtps() __asm__ volatile(".word 0x4A180001")
#define func_800A6B38_nclip() __asm__ volatile(".word 0x4B400006")
#define func_800A6B38_avsz3() __asm__ volatile(".word 0x4B58002D")
// Empty statements: HIDE keeps gcc from folding x into the next expression,
// BARRIER from moving instructions across it.
#define func_800A6B38_HIDE(x) __asm__("" : "=r"(x) : "0"(x))
#define func_800A6B38_BARRIER() __asm__ volatile("")
typedef struct { s32 xy; s32 z; } func_800A6B38_SXYZ;
typedef struct {
    u16 vertCount;
    u16 numF3, numG3, numFT3, numGT3, numF4, numG4, numFT4, numGT4;
    u8 pad12[6];
    u8* vertices;
    u32 *polysF3, *polysG3, *polysFT3, *polysGT3, *polysF4, *polysG4, *polysFT4, *polysGT4;
    u8* packets[2];
} func_800A6B38_Part;
extern u8 func_800A6B38_buf __asm__("g_KawaiState");
extern u32* func_800A6B38_render __asm__("D_800B98B8");
void func_800A6B38_c(func_800A6B38_Part* a_part) __asm__("FieldModelAddToRender");
#define func_800A6B38_AT(o) ((func_800A6B38_SXYZ*)((u32)base + (o)))
// screen positions of a polygon's vertices; idx is destroyed
#define func_800A6B38_LOOKUP3(v0, v1, v2) \
        a = b & 0xFF; a <<= 3; v0 = func_800A6B38_AT(a); \
        a = b & 0xFF00; a >>= 5; v1 = func_800A6B38_AT(a); \
        b >>= 13; b &= 0x7F8; v2 = func_800A6B38_AT(b);
#define func_800A6B38_LOOKUP4(v0, v1, v2, v3) \
        a = b & 0xFF; a <<= 3; v0 = func_800A6B38_AT(a); \
        a = b & 0xFF00; a >>= 5; v1 = func_800A6B38_AT(a); \
        a = b >> 13; a &= 0x7F8; v2 = func_800A6B38_AT(a); \
        b &= hi; b >>= 21; v3 = func_800A6B38_AT(b);
#define func_800A6B38_ldsxy3() { func_800A6B38_mtc2(a, 12); func_800A6B38_mtc2(c, 14); func_800A6B38_mtc2(b, 13); func_800A6B38_nop(); func_800A6B38_nop(); }
#define func_800A6B38_ldsxy3m() { func_800A6B38_move(t4, a); func_800A6B38_move(t5, b); func_800A6B38_move(t6, c); \
        func_800A6B38_mtc2(t4, 12); func_800A6B38_mtc2(t6, 14); func_800A6B38_mtc2(t5, 13); func_800A6B38_nop(); func_800A6B38_nop(); }
// sum of the four depths
#define func_800A6B38_SUM4(v0, v1, v2, v3) \
        b = v0->z; a = v1->z; b += a; a = v2->z; c = v3->z; b += a; a = b + c;
void func_800A6B38_c(func_800A6B38_Part* a_part) {
    s32 unused[18];
    register func_800A6B38_Part* part __asm__("$21") = a_part;
    register u32 a __asm__("$2");
    register u32 b __asm__("$3");
    register u32 c __asm__("$4");
    register u8* pkt __asm__("$5");
    register u32 i __asm__("$6");
    register u32 t4 __asm__("$12");
    register u32 t5 __asm__("$13");
    register u32 t6 __asm__("$14");
    register u32* otz __asm__("$16");
    register u32 lo __asm__("$18");
    register u32 hi __asm__("$19");
    register u32* scr __asm__("$22");
    register func_800A6B38_SXYZ* base __asm__("$24");
    register u32* render __asm__("$25");

    func_800A6B38_HIDE(part);
    {
        register u32 count __asm__("$7");
        base = (func_800A6B38_SXYZ*)0x1F800008;
        otz = (u32*)0x1F800004;
        a = func_800A6B38_buf;
        render = func_800A6B38_render;
        i = 0;
        func_800A6B38_BARRIER();
        count = part->vertCount;
        a <<= 2;
        a += (u32)part;
        b = *(u32*)(a + (s32)&((func_800A6B38_Part*)0)->packets);
        func_800A6B38_BARRIER();
        c = (u32)part->vertices;
        scr = (u32*)0x1F800000;
        if (count != 0) {
            func_800A6B38_HIDE(scr);
            pkt = (u8*)((u32)scr | 8);
            do {
                func_800A6B38_lwc2(0, 0, c);
                func_800A6B38_lwc2(1, 4, c);
                func_800A6B38_nop();
                func_800A6B38_nop();
                func_800A6B38_rtps();
                a = (u32)(pkt + 4);
                i++;
                c += 8;
                hi = 0xFF000000;
                func_800A6B38_BARRIER();
                lo = 0xFFFFFF;
                func_800A6B38_swc2(14, 0, pkt);
                func_800A6B38_swc2(19, 0, a);
                pkt += 8;
            } while (i < count);
            i = 0;
        }
    }
    {
        register u32 n __asm__("$20");
        register u32* src __asm__("$17");
        register u8* start __asm__("$23");
        n = part->numGT4;
        src = part->polysGT4;
        start = (u8*)b;
        if (n != 0) {
            pkt = (u8*)b;
            do {
                register func_800A6B38_SXYZ* v0 __asm__("$10");
                register func_800A6B38_SXYZ* v1 __asm__("$9");
                register func_800A6B38_SXYZ* v2 __asm__("$8");
                register func_800A6B38_SXYZ* v3 __asm__("$7");
                register u32 xy3 __asm__("$11");
                b = src[0];
                func_800A6B38_LOOKUP4(v0, v1, v2, v3)
                a = v0->xy;
                b = v1->xy;
                c = v2->xy;
                xy3 = v3->xy;
                func_800A6B38_ldsxy3();
                func_800A6B38_nclip();
                *(u32*)(pkt + 8) = a;
                *(u32*)(pkt + 20) = b;
                *(u32*)(pkt + 32) = c;
                *(u32*)(pkt + 44) = xy3;
                func_800A6B38_mfc2(a, 24);
                func_800A6B38_nop();
                if ((s32)a <= 0) {
                    a = *(u32*)pkt;
                    a &= hi;
                    *(u32*)pkt = a;
                    goto next1;
                }
                func_800A6B38_SUM4(v0, v1, v2, v3)
                a = (s32)a / 16;
                a <<= 2;
                a += (u32)render;
                b = *(u32*)pkt;
                a = *(u32*)a;
                b &= hi;
                a &= lo;
                b |= a;
                *(u32*)pkt = b;
                func_800A6B38_SUM4(v0, v1, v2, v3)
                c = (u32)pkt & lo;
                a = (s32)a / 16;
                a <<= 2;
                a += (u32)render;
                b = *(u32*)a;
                b &= hi;
                b |= c;
                *(u32*)a = b;
            next1:
                pkt += 52;
                i++;
                src += 8;
            } while (i < n);
        }
        a = n * 52;
        b = (u32)start + a;
        i = 0;
        n = part->numFT4;
        start = (u8*)b;
        if (n != 0) {
            pkt = (u8*)b;
            src = part->polysFT4;
            do {
                register func_800A6B38_SXYZ* v0 __asm__("$10");
                register func_800A6B38_SXYZ* v1 __asm__("$9");
                register func_800A6B38_SXYZ* v2 __asm__("$8");
                register func_800A6B38_SXYZ* v3 __asm__("$7");
                register u32 xy3 __asm__("$11");
                b = src[0];
                func_800A6B38_LOOKUP4(v0, v1, v2, v3)
                a = v0->xy;
                b = v1->xy;
                c = v2->xy;
                xy3 = v3->xy;
                func_800A6B38_ldsxy3();
                func_800A6B38_nclip();
                src += 5;
                i++;
                *(u32*)(pkt + 8) = a;
                *(u32*)(pkt + 16) = b;
                *(u32*)(pkt + 24) = c;
                *(u32*)(pkt + 32) = xy3;
                func_800A6B38_mfc2(a, 24);
                func_800A6B38_nop();
                if ((s32)a <= 0) {
                    a = *(u32*)pkt;
                    a &= hi;
                    *(u32*)pkt = a;
                    goto next2;
                }
                func_800A6B38_SUM4(v0, v1, v2, v3)
                a = (s32)a / 16;
                a <<= 2;
                t4 = a + (u32)render;
                func_800A6B38_HIDE(t4);
                b = *(u32*)pkt;
                t5 = *(u32*)t4;
                b &= hi;
                a = t5 & lo;
                b |= a;
                *(u32*)pkt = b;
                func_800A6B38_BARRIER();
                c = (u32)pkt & lo;
                b = t5 & hi;
                b |= c;
                *(u32*)t4 = b;
            next2:
                pkt += 40;
            } while (i < n);
        }
        a = n * 40;
        b = (u32)start + a;
    }
    {
        register u32 n __asm__("$17");
        register u32* src __asm__("$10");
        register u8* start __asm__("$11");
        i = 0;
        n = part->numGT3;
        src = part->polysGT3;
        start = (u8*)b;
        if (n != 0) {
            pkt = (u8*)b;
            do {
                register func_800A6B38_SXYZ* v0 __asm__("$9");
                register func_800A6B38_SXYZ* v1 __asm__("$8");
                register func_800A6B38_SXYZ* v2 __asm__("$7");
                b = src[0];
                func_800A6B38_LOOKUP3(v0, v1, v2)
                a = v0->xy;
                b = v1->xy;
                c = v2->xy;
                func_800A6B38_ldsxy3m();
                func_800A6B38_nclip();
                *(u32*)(pkt + 8) = a;
                *(u32*)(pkt + 20) = b;
                *(u32*)(pkt + 32) = c;
                func_800A6B38_move(t4, scr);
                func_800A6B38_swc2(24, 0, t4);
                a = *scr;
                if ((s32)a <= 0) {
                    a = *(u32*)pkt;
                    a &= hi;
                    *(u32*)pkt = a;
                    goto next3;
                }
                {
                    register u32 z0 __asm__("$9") = v0->z;
                    register u32 z1 __asm__("$8");
                    register u32 z2 __asm__("$7");
                    func_800A6B38_move(t4, z0);
                    z1 = v1->z;
                    func_800A6B38_move(t5, z1);
                    z2 = v2->z;
                    func_800A6B38_move(t6, z2);
                }
                func_800A6B38_mtc2(t4, 17); func_800A6B38_mtc2(t5, 18); func_800A6B38_mtc2(t6, 19);
                func_800A6B38_nop(); func_800A6B38_nop();
                func_800A6B38_avsz3();
                func_800A6B38_move(t4, otz);
                func_800A6B38_swc2(7, 0, t4);
                a = *otz;
                b = *(u32*)pkt;
                a <<= 2;
                a += (u32)render;
                a = *(u32*)a;
                b &= hi;
                a &= lo;
                b |= a;
                *(u32*)pkt = b;
                c = *otz;
                c <<= 2;
                c += (u32)render;
                a = *(u32*)c;
                b = (u32)pkt & lo;
                a &= hi;
                a |= b;
                *(u32*)c = a;
            next3:
                pkt += 40;
                i++;
                src += 6;
            } while (i < n);
        }
        a = n * 40;
        b = (u32)start + a;
        i = 0;
        n = part->numFT3;
        src = part->polysFT3;
        start = (u8*)b;
        if (n != 0) {
            pkt = (u8*)b;
            do {
                register func_800A6B38_SXYZ* v0 __asm__("$9");
                register func_800A6B38_SXYZ* v1 __asm__("$8");
                register func_800A6B38_SXYZ* v2 __asm__("$7");
                b = src[0];
                func_800A6B38_LOOKUP3(v0, v1, v2)
                a = v0->xy;
                b = v1->xy;
                c = v2->xy;
                func_800A6B38_ldsxy3();
                func_800A6B38_nclip();
                *(u32*)(pkt + 8) = a;
                *(u32*)(pkt + 16) = b;
                *(u32*)(pkt + 24) = c;
                func_800A6B38_lwc2(17, 4, v0);
                func_800A6B38_lwc2(18, 4, v1);
                func_800A6B38_lwc2(19, 4, v2);
                src += 4;
                i++;
                func_800A6B38_mfc2(a, 24);
                func_800A6B38_nop();
                if ((s32)a <= 0) {
                    a = *(u32*)pkt;
                    a &= hi;
                    *(u32*)pkt = a;
                    goto next4;
                }
                func_800A6B38_nop();
                func_800A6B38_nop();
                func_800A6B38_avsz3();
                b = *(u32*)pkt;
                func_800A6B38_BARRIER();
                func_800A6B38_mfc2(a, 7);
                func_800A6B38_nop();
                a <<= 2;
                t5 = a + (u32)render;
                func_800A6B38_HIDE(t5);
                t4 = *(u32*)t5;
                b &= hi;
                a = t4 & lo;
                b |= a;
                *(u32*)pkt = b;
                func_800A6B38_BARRIER();
                b = (u32)pkt & lo;
                a = t4 & hi;
                a |= b;
                *(u32*)t5 = a;
            next4:
                pkt += 32;
            } while (i < n);
        }
        a = n * 32;
        b = (u32)start + a;
        i = 0;
        n = part->numF3;
        src = part->polysF3;
        start = (u8*)b;
        if (n != 0) {
            pkt = (u8*)b;
            do {
                register func_800A6B38_SXYZ* v0 __asm__("$9");
                register func_800A6B38_SXYZ* v1 __asm__("$8");
                register func_800A6B38_SXYZ* v2 __asm__("$7");
                b = src[0];
                func_800A6B38_LOOKUP3(v0, v1, v2)
                a = v0->xy;
                b = v1->xy;
                c = v2->xy;
                func_800A6B38_ldsxy3m();
                func_800A6B38_nclip();
                *(u32*)(pkt + 8) = a;
                *(u32*)(pkt + 12) = b;
                *(u32*)(pkt + 16) = c;
                func_800A6B38_move(t4, scr);
                func_800A6B38_swc2(24, 0, t4);
                a = *scr;
                if ((s32)a <= 0) {
                    a = *(u32*)pkt;
                    a &= hi;
                    *(u32*)pkt = a;
                    goto next5;
                }
                {
                    register u32 z0 __asm__("$9") = v0->z;
                    register u32 z1 __asm__("$8");
                    register u32 z2 __asm__("$7");
                    func_800A6B38_move(t4, z0);
                    z1 = v1->z;
                    func_800A6B38_move(t5, z1);
                    z2 = v2->z;
                    func_800A6B38_move(t6, z2);
                }
                func_800A6B38_mtc2(t4, 17); func_800A6B38_mtc2(t5, 18); func_800A6B38_mtc2(t6, 19);
                func_800A6B38_nop(); func_800A6B38_nop();
                func_800A6B38_avsz3();
                func_800A6B38_move(t4, otz);
                func_800A6B38_swc2(7, 0, t4);
                a = *otz;
                b = *(u32*)pkt;
                a <<= 2;
                a += (u32)render;
                a = *(u32*)a;
                b &= hi;
                a &= lo;
                b |= a;
                *(u32*)pkt = b;
                c = *otz;
                c <<= 2;
                c += (u32)render;
                a = *(u32*)c;
                b = (u32)pkt & lo;
                a &= hi;
                a |= b;
                *(u32*)c = a;
            next5:
                pkt += 20;
                i++;
                src += 2;
            } while (i < n);
        }
        a = n * 20;
        b = (u32)start + a;
        i = 0;
        n = part->numG3;
        src = part->polysG3;
        start = (u8*)b;
        if (n != 0) {
            pkt = (u8*)b;
            do {
                register func_800A6B38_SXYZ* v0 __asm__("$9");
                register func_800A6B38_SXYZ* v1 __asm__("$8");
                register func_800A6B38_SXYZ* v2 __asm__("$7");
                b = src[0];
                i++;
                func_800A6B38_LOOKUP3(v0, v1, v2)
                a = v0->xy;
                b = v1->xy;
                c = v2->xy;
                func_800A6B38_ldsxy3();
                func_800A6B38_nclip();
                *(u32*)(pkt + 8) = a;
                *(u32*)(pkt + 16) = b;
                *(u32*)(pkt + 24) = c;
                func_800A6B38_lwc2(17, 4, v0);
                func_800A6B38_lwc2(18, 4, v1);
                func_800A6B38_lwc2(19, 4, v2);
                src += 4;
                func_800A6B38_mfc2(a, 24);
                func_800A6B38_nop();
                if ((s32)a <= 0) {
                    a = *(u32*)pkt;
                    a &= hi;
                    *(u32*)pkt = a;
                    goto next6;
                }
                func_800A6B38_nop();
                func_800A6B38_nop();
                func_800A6B38_avsz3();
                b = *(u32*)pkt;
                b &= hi;
                func_800A6B38_BARRIER();
                t6 = (u32)pkt & lo;
                func_800A6B38_mfc2(t4, 7);
                func_800A6B38_nop();
                a = t4 << 2;
                t5 = a + (u32)render;
                func_800A6B38_HIDE(t5);
                t4 = *(u32*)t5;
                a = t4 & lo;
                b |= a;
                *(u32*)pkt = b;
                func_800A6B38_BARRIER();
                a = t4 & hi;
                a |= t6;
                *(u32*)t5 = a;
            next6:
                pkt += 28;
            } while (i < n);
        }
        a = n * 28;
        b = (u32)start + a;
    }
    {
        register u32 n __asm__("$11");
        register u32* src __asm__("$16");
        register u8* start __asm__("$20");
        i = 0;
        n = part->numF4;
        src = part->polysF4;
        start = (u8*)b;
        if (n != 0) {
            pkt = (u8*)b;
            do {
                register func_800A6B38_SXYZ* v0 __asm__("$10");
                register func_800A6B38_SXYZ* v1 __asm__("$9");
                register func_800A6B38_SXYZ* v2 __asm__("$8");
                register func_800A6B38_SXYZ* v3 __asm__("$7");
                register u32 xy3 __asm__("$12");
                b = src[0];
                func_800A6B38_LOOKUP4(v0, v1, v2, v3)
                a = v0->xy;
                b = v1->xy;
                c = v2->xy;
                xy3 = v3->xy;
                func_800A6B38_ldsxy3();
                func_800A6B38_nclip();
                *(u32*)(pkt + 8) = a;
                *(u32*)(pkt + 12) = b;
                *(u32*)(pkt + 16) = c;
                *(u32*)(pkt + 20) = xy3;
                func_800A6B38_move(t4, scr);
                func_800A6B38_swc2(24, 0, t4);
                a = *scr;
                if ((s32)a <= 0) {
                    a = *(u32*)pkt;
                    a &= hi;
                    *(u32*)pkt = a;
                    goto next7;
                }
                func_800A6B38_SUM4(v0, v1, v2, v3)
                a = (s32)a / 16;
                a <<= 2;
                a += (u32)render;
                b = *(u32*)pkt;
                a = *(u32*)a;
                b &= hi;
                a &= lo;
                b |= a;
                *(u32*)pkt = b;
                func_800A6B38_SUM4(v0, v1, v2, v3)
                c = (u32)pkt & lo;
                a = (s32)a / 16;
                a <<= 2;
                a += (u32)render;
                b = *(u32*)a;
                b &= hi;
                b |= c;
                *(u32*)a = b;
            next7:
                pkt += 24;
                i++;
                src += 2;
            } while (i < n);
        }
        a = n * 24;
        pkt = start + a;
        n = part->numG4;
        i = 0;
        if (n != 0) {
            src = part->polysG4;
            do {
                register func_800A6B38_SXYZ* v0 __asm__("$10");
                register func_800A6B38_SXYZ* v1 __asm__("$9");
                register func_800A6B38_SXYZ* v2 __asm__("$8");
                register func_800A6B38_SXYZ* v3 __asm__("$7");
                register u32 xy3 __asm__("$12");
                b = src[0];
                i++;
                func_800A6B38_LOOKUP4(v0, v1, v2, v3)
                a = v0->xy;
                b = v1->xy;
                c = v2->xy;
                xy3 = v3->xy;
                func_800A6B38_ldsxy3();
                func_800A6B38_nclip();
                src += 5;
                *(u32*)(pkt + 8) = a;
                *(u32*)(pkt + 16) = b;
                *(u32*)(pkt + 24) = c;
                *(u32*)(pkt + 32) = xy3;
                func_800A6B38_mfc2(a, 24);
                func_800A6B38_nop();
                if ((s32)a < 0) {
                    a = *(u32*)pkt;
                    a &= hi;
                    *(u32*)pkt = a;
                    goto next8;
                }
                b = v0->z;
                a = v1->z;
                c = v3->z;
                t4 = v2->z;
                b += a;
                b += c;
                a = b + t4;
                if ((s32)a <= 0) {
                    a += 15;
                }
                a = (s32)a >> 4;
                a <<= 2;
                t4 = a + (u32)render;
                func_800A6B38_HIDE(t4);
                b = *(u32*)pkt;
                t5 = *(u32*)t4;
                b &= hi;
                a = t5 & lo;
                b |= a;
                *(u32*)pkt = b;
                func_800A6B38_BARRIER();
                c = (u32)pkt & lo;
                b = t5 & hi;
                b |= c;
                *(u32*)t4 = b;
            next8:
                pkt += 36;
            } while (i < n);
        }
    }
}
