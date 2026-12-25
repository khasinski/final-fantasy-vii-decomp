//! PSYQ=3.3 CC1=2.6.3
#include "common.h"

// NON-MATCHING: 28 of 594 words differ. The demo has a load in 8 branch delay
// slots, which this gcc never emits. Same behaviour in emulation.
// Previews field FieldModelAddToRender - projects the vertices of one model
// part to the scratchpad (0x1F800008: {sxy, sz} each) and links the packets of
// its visible polygons into the ordering table.
// Newer version of the Sampler's FieldModelAddToRender.
// Every GTE macro is one instruction, as in PsyQ's inline_c.h.
#define FMAdd_mtc2(v, n) __asm__ volatile("mtc2 %0,$" #n : : "r"(v))
#define FMAdd_mfc2(v, n) __asm__ volatile("mfc2 %0,$" #n : "=r"(v))
#define FMAdd_lwc2(n, o, p) __asm__ volatile("lwc2 $" #n "," #o "(%0)" : : "r"(p))
#define FMAdd_swc2(n, o, p) __asm__ volatile("swc2 $" #n "," #o "(%0)" : : "r"(p) : "memory")
#define FMAdd_nop() __asm__ volatile("nop")
#define FMAdd_rtpt() __asm__ volatile(".word 0x4A280030")
#define FMAdd_rtps() __asm__ volatile(".word 0x4A180001")
#define FMAdd_nclip() __asm__ volatile(".word 0x4B400006")
#define FMAdd_avsz3() __asm__ volatile(".word 0x4B58002D")
// Empty statements: HIDE keeps gcc from folding x into the next expression,
// BARRIER from moving instructions across it.
#define FMAdd_HIDE(x) __asm__("" : "=r"(x) : "0"(x))
#define FMAdd_BARRIER() __asm__ volatile("" : : : "$15")
#define FMAdd_USE(x) __asm__ volatile("" : : "r"(x))
typedef struct { s32 xy; s32 z; } FMAdd_SXYZ;
typedef struct { u32 tag, c0; s32 xy0; u32 t0, c1; s32 xy1; u32 t1, c2; s32 xy2; u32 t2, c3; s32 xy3; u32 t3; } FMAdd_GT4;
typedef struct { u32 tag, c0; s32 xy0; u32 t0, c1; s32 xy1; u32 t1, c2; s32 xy2; u32 t2; } FMAdd_GT3;
typedef struct { u32 tag, c0; s32 xy0; u32 t0; s32 xy1; u32 t1; s32 xy2; u32 t2; s32 xy3; u32 t3; } FMAdd_FT4;
typedef struct { u32 tag, c0; s32 xy0; u32 t0; s32 xy1; u32 t1; s32 xy2; u32 t2; } FMAdd_FT3;
typedef struct { u32 tag, c0; s32 xy0, xy1, xy2; } FMAdd_F3;
typedef struct { u32 tag, c0; s32 xy0, xy1, xy2, xy3; } FMAdd_F4;
typedef struct { u32 tag, c0; s32 xy0; u32 c1; s32 xy1; u32 c2; s32 xy2; } FMAdd_G3;
typedef struct { u32 tag, c0; s32 xy0; u32 c1; s32 xy1; u32 c2; s32 xy2; u32 c3; s32 xy3; } FMAdd_G4;
typedef struct {
    u8 visible, bone, vertCount, texCount;
    u32 counts0;            // GT4, GT3, FT4, FT3
    u32 counts1;            // F3, F4, G3, G4
    u8 padC[0xA];
    u16 packetSize;
    u8* data;
    u8* packets;
} FMAdd_Part;
extern u32* FMAdd_render __asm__("g_FieldCurrentRenderData");
extern u8 FMAdd_buf __asm__("g_FieldPrimitiveBufferIndex");
void FMAdd_c(FMAdd_Part* a_part) __asm__("FieldModelAddToRender");
#define FMAdd_AT(o) ((FMAdd_SXYZ*)((u32)base + (o)))
void FMAdd_c(FMAdd_Part* a_part) {
    s32 unused[18];
    register FMAdd_Part* part __asm__("$23") = a_part;
    register u32 a __asm__("$2");
    register u32 b __asm__("$3");
    register u32 c __asm__("$4");
    register u32 i __asm__("$7");
    register u32 n __asm__("$17");
    register u32* src __asm__("$8");
    register u8* pkt __asm__("$6");
    register u8* q __asm__("$24");
    register FMAdd_SXYZ* base __asm__("$16");
    register u32* render __asm__("$18");
    register u32 lo __asm__("$19");
    register u32 hi __asm__("$22");
    u32 counts;

    FMAdd_HIDE(part);
    {
        register u32 count __asm__("$6") = part->vertCount;
        register FMAdd_SXYZ* out __asm__("$5");
        u32 third;
        base = (FMAdd_SXYZ*)0x1F800008;
        i = 0;
        a = (u32)part->data;
        render = FMAdd_render;
        third = count / 3;
        src = (u32*)(a + 4);
        FMAdd_BARRIER();
        out = (FMAdd_SXYZ*)0x1F800008;
        a = third;
        n = a & 0xFF;
        FMAdd_BARRIER();
        FMAdd_BARRIER();
        if (n != 0) {
            do {
                FMAdd_lwc2(0, 0, src);
                FMAdd_lwc2(1, 4, src);
                FMAdd_lwc2(2, 8, src);
                FMAdd_lwc2(3, 12, src);
                FMAdd_lwc2(4, 16, src);
                FMAdd_lwc2(5, 20, src);
                FMAdd_nop();
                FMAdd_nop();
                FMAdd_rtpt();
                src += 6;
                i++;
                FMAdd_swc2(12, 0, out);
                FMAdd_swc2(13, 8, out);
                FMAdd_swc2(14, 16, out);
                FMAdd_swc2(17, 4, out);
                FMAdd_swc2(18, 12, out);
                FMAdd_swc2(19, 20, out);
                out += 3;
            } while (i < n);
        }
        FMAdd_BARRIER();
        b = n << 1;
        i = b + n;
        if (i < count) {
            a = i << 3;     // leftover: the vertex offset, not used
            FMAdd_USE(a);
            do {
                FMAdd_lwc2(0, 0, src);
                FMAdd_lwc2(1, 4, src);
                FMAdd_nop();
                FMAdd_nop();
                FMAdd_rtps();
                src += 2;
                i++;
                FMAdd_swc2(14, 0, out);
                FMAdd_swc2(19, 4, out);
                out++;
            } while (i < count);
        }
    }
    {
        a = FMAdd_buf;
        pkt = part->packets;
        i = 0;
        if (a) {
            a = part->packetSize;
            pkt += a;
        }
        counts = part->counts0;
        hi = 0xFF000000;
        FMAdd_BARRIER();
        lo = 0xFFFFFF;
        FMAdd_BARRIER();
        n = counts & 0xFF;
        if (n != 0) {
            q = pkt + 44;
            do {
                register FMAdd_SXYZ* v0 __asm__("$25");
                register FMAdd_SXYZ* v1 __asm__("$11");
                register FMAdd_SXYZ* v2 __asm__("$10");
                register FMAdd_SXYZ* v3 __asm__("$9");
                register s32 xy3 __asm__("$5");
                register u32 tag __asm__("$20");
                register u32 cleared __asm__("$14");
                b = src[0];
                a = (b & 0xFF) << 3;
                v0 = FMAdd_AT(a);
                a = (b & 0xFF00) >> 5;
                v1 = FMAdd_AT(a);
                a = b >> 13;
                a &= 0x7F8;
                v2 = FMAdd_AT(a);
                b >>= 24;
                b <<= 3;
                v3 = FMAdd_AT(b);
                a = v0->xy;
                b = v1->xy;
                c = v2->xy;
                FMAdd_mtc2(a, 12);
                FMAdd_mtc2(c, 14);
                FMAdd_mtc2(b, 13);
                i++;
                src += 6;
                FMAdd_HIDE(src);
                FMAdd_nclip();
                tag = *(u32*)pkt;
                *(s32*)(q + -36) = a;
                *(s32*)(q + -24) = b;
                *(s32*)(q + -12) = c;
                cleared = tag & hi;
                FMAdd_BARRIER();
                q += 52;
                FMAdd_mfc2(a, 24);
                xy3 = v3->xy;
                if ((s32)a <= 0) {
                    *(u32*)pkt = cleared;
                } else {
                    register u32 z1 __asm__("$21");
                    register u32* ot __asm__("$12");
                    register u32 old __asm__("$13");
                    b = v0->z;
                    *(s32*)(q + -52) = xy3;
                    z1 = v1->z;
                    a = v2->z;
                    c = v3->z;
                    b += z1;
                    b += a;
                    a = b + c;
                    a = (s32)a / 16;
                    FMAdd_BARRIER();
                    a <<= 2;
                    ot = (u32*)(a + (u32)render);
                    FMAdd_HIDE(ot);
                    old = *ot;
                    a = old & lo;
                    b = cleared | a;
                    *(u32*)pkt = b;
                    FMAdd_BARRIER();
                    c = (u32)pkt & lo;
                    b = old & hi;
                    b |= c;
                    *ot = b;
                }
                pkt += 52;
            } while (i < n);
        }
        a = counts & 0xFF00;
        n = a >> 8;
        i = 0;
        if (n != 0) {
            register u32 idx __asm__("$14");
            q = pkt + 32;
            idx = src[0];
            do {
                register FMAdd_SXYZ* v0 __asm__("$11");
                register FMAdd_SXYZ* v1 __asm__("$10");
                register FMAdd_SXYZ* v2 __asm__("$5");
                register u32 tag __asm__("$20");
                a = (idx & 0xFF) << 3;
                v0 = FMAdd_AT(a);
                a = (idx & 0xFF00) >> 5;
                v1 = FMAdd_AT(a);
                b = idx >> 13;
                b &= 0x7F8;
                v2 = FMAdd_AT(b);
                a = v0->xy;
                b = v1->xy;
                c = v2->xy;
                FMAdd_mtc2(a, 12);
                FMAdd_mtc2(c, 14);
                FMAdd_mtc2(b, 13);
                i++;
                src += 5;
                FMAdd_HIDE(src);
                FMAdd_nclip();
                tag = *(u32*)pkt;
                *(s32*)(q + -24) = a;
                *(s32*)(q + -12) = b;
                *(s32*)(q + 0) = c;
                q += 40;
                FMAdd_mfc2(a, 24);
                FMAdd_nop();
                if ((s32)a <= 0) {
                    FMAdd_BARRIER();
                    a = tag & hi;
                    idx = src[0];
                    *(u32*)pkt = a;
                } else {
                    register u32 self __asm__("$21");
                    register u32* ot __asm__("$12");
                    register u32 old __asm__("$13");
                    FMAdd_lwc2(17, 4, v0);
                    FMAdd_lwc2(18, 4, v1);
                    FMAdd_lwc2(19, 4, v2);
                    FMAdd_nop();
                    FMAdd_nop();
                    FMAdd_avsz3();
                    idx = src[0];
                    FMAdd_BARRIER();
                    b = tag & hi;
                    self = (u32)pkt & lo;
                    FMAdd_mfc2(a, 7);
                    FMAdd_nop();
                    a <<= 2;
                    ot = (u32*)(a + (u32)render);
                    FMAdd_HIDE(ot);
                    old = *ot;
                    a = old & lo;
                    b |= a;
                    *(u32*)pkt = b;
                    FMAdd_BARRIER();
                    a = old & hi;
                    a |= self;
                    *ot = a;
                }
                pkt += 40;
            } while (i < n);
        }
        a = counts >> 16;
        n = a & 0xFF;
        i = 0;
        if (n != 0) {
            q = pkt + 32;
            do {
                register FMAdd_SXYZ* v0 __asm__("$25");
                register FMAdd_SXYZ* v1 __asm__("$11");
                register FMAdd_SXYZ* v2 __asm__("$10");
                register FMAdd_SXYZ* v3 __asm__("$9");
                register s32 xy3 __asm__("$5");
                register u32 tag __asm__("$20");
                register u32 cleared __asm__("$14");
                b = src[0];
                a = (b & 0xFF) << 3;
                v0 = FMAdd_AT(a);
                a = (b & 0xFF00) >> 5;
                v1 = FMAdd_AT(a);
                a = b >> 13;
                a &= 0x7F8;
                v2 = FMAdd_AT(a);
                b >>= 24;
                b <<= 3;
                v3 = FMAdd_AT(b);
                a = v0->xy;
                b = v1->xy;
                c = v2->xy;
                FMAdd_mtc2(a, 12);
                FMAdd_mtc2(c, 14);
                FMAdd_mtc2(b, 13);
                i++;
                src += 3;
                FMAdd_HIDE(src);
                FMAdd_nclip();
                tag = *(u32*)pkt;
                *(s32*)(q + -24) = a;
                *(s32*)(q + -16) = b;
                *(s32*)(q + -8) = c;
                cleared = tag & hi;
                FMAdd_BARRIER();
                q += 40;
                FMAdd_mfc2(a, 24);
                xy3 = v3->xy;
                if ((s32)a <= 0) {
                    *(u32*)pkt = cleared;
                } else {
                    register u32 z1 __asm__("$21");
                    register u32* ot __asm__("$12");
                    register u32 old __asm__("$13");
                    b = v0->z;
                    *(s32*)(q + -40) = xy3;
                    z1 = v1->z;
                    a = v2->z;
                    c = v3->z;
                    b += z1;
                    b += a;
                    a = b + c;
                    a = (s32)a / 16;
                    FMAdd_BARRIER();
                    a <<= 2;
                    ot = (u32*)(a + (u32)render);
                    FMAdd_HIDE(ot);
                    old = *ot;
                    a = old & lo;
                    b = cleared | a;
                    *(u32*)pkt = b;
                    FMAdd_BARRIER();
                    c = (u32)pkt & lo;
                    b = old & hi;
                    b |= c;
                    *ot = b;
                }
                pkt += 40;
            } while (i < n);
        }
        n = counts >> 24;
        i = 0;
        if (n != 0) {
            register u32 idx __asm__("$14");
            q = pkt + 24;
            idx = src[0];
            do {
                register FMAdd_SXYZ* v0 __asm__("$11");
                register FMAdd_SXYZ* v1 __asm__("$10");
                register FMAdd_SXYZ* v2 __asm__("$5");
                register u32 tag __asm__("$20");
                a = (idx & 0xFF) << 3;
                v0 = FMAdd_AT(a);
                a = (idx & 0xFF00) >> 5;
                v1 = FMAdd_AT(a);
                b = idx >> 13;
                b &= 0x7F8;
                v2 = FMAdd_AT(b);
                a = v0->xy;
                b = v1->xy;
                c = v2->xy;
                FMAdd_mtc2(a, 12);
                FMAdd_mtc2(c, 14);
                FMAdd_mtc2(b, 13);
                i++;
                src += 3;
                FMAdd_HIDE(src);
                FMAdd_nclip();
                tag = *(u32*)pkt;
                *(s32*)(q + -16) = a;
                *(s32*)(q + -8) = b;
                *(s32*)(q + 0) = c;
                q += 32;
                FMAdd_mfc2(a, 24);
                FMAdd_nop();
                if ((s32)a <= 0) {
                    FMAdd_BARRIER();
                    a = tag & hi;
                    idx = src[0];
                    *(u32*)pkt = a;
                } else {
                    register u32 self __asm__("$21");
                    register u32* ot __asm__("$12");
                    register u32 old __asm__("$13");
                    FMAdd_lwc2(17, 4, v0);
                    FMAdd_lwc2(18, 4, v1);
                    FMAdd_lwc2(19, 4, v2);
                    b = tag & hi;
                    self = (u32)pkt & lo;
                    FMAdd_avsz3();
                    idx = src[0];
                    FMAdd_mfc2(a, 7);
                    FMAdd_nop();
                    a <<= 2;
                    ot = (u32*)(a + (u32)render);
                    FMAdd_HIDE(ot);
                    old = *ot;
                    a = old & lo;
                    b |= a;
                    *(u32*)pkt = b;
                    FMAdd_BARRIER();
                    a = old & hi;
                    a |= self;
                    *ot = a;
                }
                pkt += 32;
            } while (i < n);
        }
        counts = part->counts1;
        FMAdd_BARRIER();
        n = counts & 0xFF;
        i = 0;
        if (n != 0) {
            register u32 idx __asm__("$14");
            q = pkt + 16;
            idx = src[0];
            do {
                register FMAdd_SXYZ* v0 __asm__("$11");
                register FMAdd_SXYZ* v1 __asm__("$10");
                register FMAdd_SXYZ* v2 __asm__("$5");
                register u32 tag __asm__("$20");
                a = (idx & 0xFF) << 3;
                v0 = FMAdd_AT(a);
                a = (idx & 0xFF00) >> 5;
                v1 = FMAdd_AT(a);
                b = idx >> 13;
                b &= 0x7F8;
                v2 = FMAdd_AT(b);
                a = v0->xy;
                b = v1->xy;
                c = v2->xy;
                FMAdd_mtc2(a, 12);
                FMAdd_mtc2(c, 14);
                FMAdd_mtc2(b, 13);
                i++;
                src += 2;
                FMAdd_HIDE(src);
                FMAdd_nclip();
                tag = *(u32*)pkt;
                *(s32*)(q + -8) = a;
                *(s32*)(q + -4) = b;
                *(s32*)(q + 0) = c;
                q += 20;
                FMAdd_mfc2(a, 24);
                FMAdd_nop();
                if ((s32)a <= 0) {
                    FMAdd_BARRIER();
                    a = tag & hi;
                    idx = src[0];
                    *(u32*)pkt = a;
                } else {
                    register u32 self __asm__("$21");
                    register u32* ot __asm__("$12");
                    register u32 old __asm__("$13");
                    FMAdd_lwc2(17, 4, v0);
                    FMAdd_lwc2(18, 4, v1);
                    FMAdd_lwc2(19, 4, v2);
                    b = tag & hi;
                    self = (u32)pkt & lo;
                    FMAdd_avsz3();
                    idx = src[0];
                    FMAdd_mfc2(a, 7);
                    FMAdd_nop();
                    a <<= 2;
                    ot = (u32*)(a + (u32)render);
                    FMAdd_HIDE(ot);
                    old = *ot;
                    a = old & lo;
                    b |= a;
                    *(u32*)pkt = b;
                    FMAdd_BARRIER();
                    a = old & hi;
                    a |= self;
                    *ot = a;
                }
                pkt += 20;
            } while (i < n);
        }
        a = counts & 0xFF00;
        n = a >> 8;
        i = 0;
        if (n != 0) {
            q = pkt + 20;
            do {
                register FMAdd_SXYZ* v0 __asm__("$25");
                register FMAdd_SXYZ* v1 __asm__("$11");
                register FMAdd_SXYZ* v2 __asm__("$10");
                register FMAdd_SXYZ* v3 __asm__("$9");
                register s32 xy3 __asm__("$5");
                register u32 tag __asm__("$20");
                register u32 cleared __asm__("$14");
                b = src[0];
                a = (b & 0xFF) << 3;
                v0 = FMAdd_AT(a);
                a = (b & 0xFF00) >> 5;
                v1 = FMAdd_AT(a);
                a = b >> 13;
                a &= 0x7F8;
                v2 = FMAdd_AT(a);
                b >>= 24;
                b <<= 3;
                v3 = FMAdd_AT(b);
                a = v0->xy;
                b = v1->xy;
                c = v2->xy;
                FMAdd_mtc2(a, 12);
                FMAdd_mtc2(c, 14);
                FMAdd_mtc2(b, 13);
                src += 2;
                FMAdd_HIDE(src);
                i++;
                FMAdd_nclip();
                tag = *(u32*)pkt;
                *(s32*)(q + -12) = a;
                *(s32*)(q + -8) = b;
                *(s32*)(q + -4) = c;
                cleared = tag & hi;
                FMAdd_BARRIER();
                q += 24;
                FMAdd_mfc2(a, 24);
                xy3 = v3->xy;
                if ((s32)a <= 0) {
                    *(u32*)pkt = cleared;
                } else {
                    register u32 z1 __asm__("$21");
                    register u32* ot __asm__("$12");
                    register u32 old __asm__("$13");
                    b = v0->z;
                    *(s32*)(q + -24) = xy3;
                    z1 = v1->z;
                    a = v2->z;
                    c = v3->z;
                    b += z1;
                    b += a;
                    a = b + c;
                    a = (s32)a / 16;
                    FMAdd_BARRIER();
                    a <<= 2;
                    ot = (u32*)(a + (u32)render);
                    FMAdd_HIDE(ot);
                    old = *ot;
                    a = old & lo;
                    b = cleared | a;
                    *(u32*)pkt = b;
                    FMAdd_BARRIER();
                    c = (u32)pkt & lo;
                    b = old & hi;
                    b |= c;
                    *ot = b;
                }
                pkt += 24;
            } while (i < n);
        }
        a = counts >> 16;
        n = a & 0xFF;
        i = 0;
        if (n != 0) {
            register u32 idx __asm__("$14");
            q = pkt + 24;
            idx = src[0];
            do {
                register FMAdd_SXYZ* v0 __asm__("$11");
                register FMAdd_SXYZ* v1 __asm__("$10");
                register FMAdd_SXYZ* v2 __asm__("$5");
                register u32 tag __asm__("$20");
                a = (idx & 0xFF) << 3;
                v0 = FMAdd_AT(a);
                a = (idx & 0xFF00) >> 5;
                v1 = FMAdd_AT(a);
                b = idx >> 13;
                b &= 0x7F8;
                v2 = FMAdd_AT(b);
                a = v0->xy;
                b = v1->xy;
                c = v2->xy;
                FMAdd_mtc2(a, 12);
                FMAdd_mtc2(c, 14);
                FMAdd_mtc2(b, 13);
                i++;
                src += 4;
                FMAdd_HIDE(src);
                FMAdd_nclip();
                tag = *(u32*)pkt;
                *(s32*)(q + -16) = a;
                *(s32*)(q + -8) = b;
                *(s32*)(q + 0) = c;
                q += 28;
                FMAdd_mfc2(a, 24);
                FMAdd_nop();
                if ((s32)a <= 0) {
                    FMAdd_BARRIER();
                    a = tag & hi;
                    idx = src[0];
                    *(u32*)pkt = a;
                } else {
                    register u32 self __asm__("$21");
                    register u32* ot __asm__("$12");
                    register u32 old __asm__("$4");
                    FMAdd_lwc2(17, 4, v0);
                    FMAdd_lwc2(18, 4, v1);
                    FMAdd_lwc2(19, 4, v2);
                    b = tag & hi;
                    self = (u32)pkt & lo;
                    FMAdd_avsz3();
                    idx = src[0];
                    FMAdd_mfc2(a, 7);
                    FMAdd_nop();
                    a <<= 2;
                    ot = (u32*)(a + (u32)render);
                    FMAdd_HIDE(ot);
                    old = *ot;
                    a = old & lo;
                    b |= a;
                    *(u32*)pkt = b;
                    FMAdd_BARRIER();
                    a = old & hi;
                    a |= self;
                    *ot = a;
                }
                pkt += 28;
            } while (i < n);
        }
        n = counts >> 24;
        i = 0;
        if (n != 0) {
            q = pkt + 32;
            do {
                register FMAdd_SXYZ* v0 __asm__("$25");
                register FMAdd_SXYZ* v1 __asm__("$11");
                register FMAdd_SXYZ* v2 __asm__("$10");
                register FMAdd_SXYZ* v3 __asm__("$9");
                register s32 xy3 __asm__("$5");
                register u32 tag __asm__("$20");
                register u32 cleared __asm__("$14");
                b = src[0];
                a = (b & 0xFF) << 3;
                v0 = FMAdd_AT(a);
                a = (b & 0xFF00) >> 5;
                v1 = FMAdd_AT(a);
                a = b >> 13;
                a &= 0x7F8;
                v2 = FMAdd_AT(a);
                b >>= 24;
                b <<= 3;
                v3 = FMAdd_AT(b);
                a = v0->xy;
                b = v1->xy;
                c = v2->xy;
                FMAdd_mtc2(a, 12);
                FMAdd_mtc2(c, 14);
                FMAdd_mtc2(b, 13);
                i++;
                src += 5;
                FMAdd_HIDE(src);
                FMAdd_nclip();
                tag = *(u32*)pkt;
                *(s32*)(q + -24) = a;
                *(s32*)(q + -16) = b;
                *(s32*)(q + -8) = c;
                cleared = tag & hi;
                FMAdd_BARRIER();
                q += 36;
                FMAdd_mfc2(a, 24);
                xy3 = v3->xy;
                if ((s32)a <= 0) {
                    *(u32*)pkt = cleared;
                } else {
                    register u32 z1 __asm__("$21");
                    register u32* ot __asm__("$12");
                    register u32 old __asm__("$13");
                    b = v0->z;
                    *(s32*)(q + -36) = xy3;
                    z1 = v1->z;
                    a = v2->z;
                    c = v3->z;
                    b += z1;
                    b += a;
                    a = b + c;
                    a = (s32)a / 16;
                    FMAdd_BARRIER();
                    a <<= 2;
                    ot = (u32*)(a + (u32)render);
                    FMAdd_HIDE(ot);
                    old = *ot;
                    a = old & lo;
                    b = cleared | a;
                    *(u32*)pkt = b;
                    FMAdd_BARRIER();
                    c = (u32)pkt & lo;
                    b = old & hi;
                    b |= c;
                    *ot = b;
                }
                pkt += 36;
            } while (i < n);
        }
    }
}
