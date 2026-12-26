#include "common.h"

// Draws a model: textured then shaded triangles and quads, with mirroring (flags 1/2/4),
// screen clipping and optional depth cueing. The original has two copies of the four loops
// (fog == 0 and fog != 0); here it is one with tests inside.
// PsyQ inline_c style wrappers, one GTE access each (gcc and maspsx do not know the
// coprocessor delay slots, so the nops are part of the wrapper).
#define func_800B4230_mfc2(v, r) __asm__ volatile("mfc2 %0,$" #r ";nop" : "=r"(v))
#define func_800B4230_cfc2(v, r) __asm__ volatile("cfc2 %0,$" #r ";nop" : "=r"(v))
#define func_800B4230_mtc2(v, r) __asm__ volatile("mtc2 %0,$" #r : : "r"(v))
#define func_800B4230_ctc2(v, r) __asm__ volatile("ctc2 %0,$" #r : : "r"(v))
#define func_800B4230_lwc2(r, p) __asm__ volatile("lwc2 $" #r ",0(%0)" : : "r"(p) : "memory")
#define func_800B4230_swc2(r, p) __asm__ volatile("swc2 $" #r ",0(%0)" : : "r"(p) : "memory")
#define func_800B4230_rtps() __asm__ volatile("nop;nop;.word 0x4A180001")
#define func_800B4230_rtpt() __asm__ volatile("nop;nop;.word 0x4A280030")
#define func_800B4230_nclip() __asm__ volatile("nop;nop;.word 0x4B400006")
#define func_800B4230_avsz3() __asm__ volatile("nop;nop;.word 0x4B58002D")
#define func_800B4230_avsz4() __asm__ volatile("nop;nop;.word 0x4B68002E")
#define func_800B4230_dpcs() __asm__ volatile("nop;nop;.word 0x4A780010")
#define func_800B4230_dpct() __asm__ volatile("nop;nop;.word 0x4AF8002A")

// The clip helpers of the original (reached with jal, they leave through `jr $at` into
// the loop tail when the face is off screen): true when every x or every y is past the
// same screen edge (320 x 166).
static inline s32 func_800B4230_ClipTri(s32 a, s32 b, s32 c) {
    if ((a << 16) < 0) {
        if ((b << 16) < 0 && (c << 16) < 0) return 1;
    } else if ((a << 16) >= (320 << 16) && (b << 16) >= (320 << 16) && (c << 16) >= (320 << 16)) {
        return 1;
    }
    if (a < 0) {
        if (b < 0 && c < 0) return 1;
    } else if (a >= (166 << 16) && b >= (166 << 16) && c >= (166 << 16)) {
        return 1;
    }
    return 0;
}

static inline s32 func_800B4230_ClipQuad(s32 a, s32 b, s32 c, s32 d) {
    if ((a << 16) < 0) {
        if ((b << 16) < 0 && (c << 16) < 0 && (d << 16) < 0) return 1;
    } else if ((a << 16) >= (320 << 16) && (b << 16) >= (320 << 16) && (c << 16) >= (320 << 16) &&
               (d << 16) >= (320 << 16)) {
        return 1;
    }
    if (a < 0) {
        if (b < 0 && c < 0 && d < 0) return 1;
    } else if (a >= (166 << 16) && b >= (166 << 16) && c >= (166 << 16) && d >= (166 << 16)) {
        return 1;
    }
    return 0;
}

// Puts a primitive of `words` words at the head of its ordering table entry.
static inline void func_800B4230_Link(u32* ot, s32 shift, u32* prim, u32 words) {
    s32 otz;

    func_800B4230_mfc2(otz, 7);
    ot += otz >> shift;
    prim[0] = (*ot & 0xFFFFFF) | (words << 24);
    *ot = (u32)prim & 0xFFFFFF;
}

static inline void func_800B4230_Load3(u8* vtx, s16* face) {
    u8* p;

    p = vtx + face[0];
    func_800B4230_lwc2(0, p);
    func_800B4230_lwc2(1, p + 4);
    p = vtx + face[1];
    func_800B4230_lwc2(2, p);
    func_800B4230_lwc2(3, p + 4);
    p = vtx + face[2];
    func_800B4230_lwc2(4, p);
    func_800B4230_lwc2(5, p + 4);
}

static inline void func_800B4230_Load1(u8* vtx, s32 ofs) {
    u8* p;

    p = vtx + ofs;
    func_800B4230_lwc2(0, p);
    func_800B4230_lwc2(1, p + 4);
}

void func_800B4230_FlipX(void) __asm__("BattleModelFlipR11R21R31");
void func_800B4230_FlipY(void) __asm__("BattleModelFlipR12R22R32");
void func_800B4230_FlipZ(void) __asm__("BattleModelFlipR13R23R33");

// Colour of a flat face: grey level in the low byte of attr, blend bits in the high one.
static inline u32 func_800B4230_Color(s32 attr, u32 code, u32 semi) {
    u32 grey;

    grey = attr & 0xFF;
    return code | grey | (grey << 8) | (grey << 16) | semi | ((attr & 0xFF00) << 16);
}

void* func_800B4230_c(s32* model, u32* ot, s32 depth, u8* prim, s32 flags, u32 fog, u32 clutAdd, s32* seenOut, s32* drawnOut) __asm__("BattleSceneModelAddPrims");
void* func_800B4230_c(s32* model, u32* ot, s32 depth, u8* prim, s32 flags, u32 fog, u32 clutAdd, s32* seenOut, s32* drawnOut) {
    s32 a, b, c, d;
    s32 n;
    s32 gte;
    u8* vtx;
    u8* face;
    s32 mirror;
    s32 seen;
    s32 drawn;
    s32 tpage;
    u32 semi;
    u32 rgb;

    clutAdd <<= 16;
    seen = 0;
    drawn = 0;
    depth = 14 - depth;
    vtx = (u8*)(model + 1);
    face = vtx + *model;
    semi = 0;
    if (flags & 8) semi = 0x02000000;
    mirror = 0;
    if (flags & 1) {
        func_800B4230_FlipX();
        mirror = ~mirror;
    }
    if (flags & 2) {
        func_800B4230_FlipY();
        mirror = ~mirror;
    }
    if (flags & 4) {
        func_800B4230_FlipZ();
        mirror = ~mirror;
    }
    // Bit 15 of the cue factor: depth cue the textured faces too, not only the shaded ones.
    if (fog != 0 && (flags & 0x10)) fog |= 0x8000;

    // textured triangles (POLY_FT3)
    n = ((s16*)face)[0];
    tpage = ((s16*)face)[1] | 0x20;
    face += 4;
    seen += n;
    if (n != 0) {
        n--;
        do {
            func_800B4230_Load3(vtx, (s16*)face);
            face += 0x10;
            func_800B4230_rtpt();
            func_800B4230_cfc2(gte, 31);
            func_800B4230_nclip();
            if (gte & 0x60000) continue; // depth saturated or division overflow
            func_800B4230_mfc2(gte, 24);
            if (gte == 0 || (gte ^ mirror) < 0) continue;
            func_800B4230_mfc2(a, 12);
            func_800B4230_mfc2(b, 13);
            func_800B4230_mfc2(c, 14);
            if (func_800B4230_ClipTri(a, b, c)) continue;
            *(u32*)(prim + 0x08) = a;
            *(u32*)(prim + 0x10) = b;
            *(u32*)(prim + 0x18) = c;
            func_800B4230_avsz3();
            func_800B4230_Link(ot, depth, (u32*)prim, 7);
            *(u32*)(prim + 0x0C) = *(u32*)(face - 0x8) + clutAdd;
            *(u16*)(prim + 0x14) = *(u16*)(face - 0x4);
            *(u16*)(prim + 0x1C) = *(u16*)(face - 0x2);
            *(u16*)(prim + 0x16) = tpage;
            rgb = func_800B4230_Color(*(s16*)(face - 0xA), 0x24000000, semi);
            if (fog & 0x8000) {
                func_800B4230_mtc2(rgb, 6);
                func_800B4230_mtc2(fog & 0x7FFF, 8);
                func_800B4230_dpcs();
                func_800B4230_mfc2(rgb, 22);
            }
            *(u32*)(prim + 0x04) = rgb;
            prim += 0x20;
            drawn += 1;
        } while (n-- != 0);
    }

    // textured quads (POLY_FT4)
    n = *(s32*)face;
    face += 4;
    seen += n * 2;
    if (n != 0) {
        n--;
        do {
            func_800B4230_Load3(vtx, (s16*)face);
            face += 0x14;
            func_800B4230_rtpt();
            func_800B4230_cfc2(gte, 31);
            func_800B4230_nclip();
            if (gte & 0x60000) continue; // depth saturated or division overflow
            func_800B4230_mfc2(gte, 24);
            if ((gte ^ mirror) < 0) continue;
            func_800B4230_mfc2(a, 12);
            func_800B4230_mfc2(b, 13);
            func_800B4230_mfc2(c, 14);
            func_800B4230_Load1(vtx, *(s16*)(face - 0xE));
            func_800B4230_rtps();
            func_800B4230_mfc2(d, 14);
            if (func_800B4230_ClipQuad(a, b, c, d)) continue;
            *(u32*)(prim + 0x08) = a;
            *(u32*)(prim + 0x10) = b;
            *(u32*)(prim + 0x18) = c;
            *(u32*)(prim + 0x20) = d;
            func_800B4230_avsz4();
            func_800B4230_Link(ot, depth, (u32*)prim, 9);
            *(u32*)(prim + 0x0C) = *(u32*)(face - 0xC) + clutAdd;
            *(u16*)(prim + 0x14) = *(u16*)(face - 0x8);
            *(u16*)(prim + 0x1C) = *(u16*)(face - 0x6);
            *(u16*)(prim + 0x24) = *(u16*)(face - 0x4);
            *(u16*)(prim + 0x16) = tpage;
            rgb = func_800B4230_Color(*(s16*)(face - 0x2), 0x2C000000, semi);
            if (fog & 0x8000) {
                func_800B4230_mtc2(rgb, 6);
                func_800B4230_mtc2(fog & 0x7FFF, 8);
                func_800B4230_dpcs();
                func_800B4230_mfc2(rgb, 22);
            }
            *(u32*)(prim + 0x04) = rgb;
            prim += 0x28;
            drawn += 2;
        } while (n-- != 0);
    }

    // shaded triangles (POLY_G3)
    n = *(s32*)face;
    face += 4;
    seen += n;
    if (n != 0) {
        n--;
        do {
            func_800B4230_Load3(vtx, (s16*)face);
            face += 0x14;
            func_800B4230_rtpt();
            func_800B4230_cfc2(gte, 31);
            func_800B4230_nclip();
            if (gte & 0x60000) continue; // depth saturated or division overflow
            func_800B4230_mfc2(gte, 24);
            if (gte == 0 || (gte ^ mirror) < 0) continue;
            func_800B4230_mfc2(a, 12);
            func_800B4230_mfc2(b, 13);
            func_800B4230_mfc2(c, 14);
            if (func_800B4230_ClipTri(a, b, c)) continue;
            *(u32*)(prim + 0x08) = a;
            *(u32*)(prim + 0x10) = b;
            *(u32*)(prim + 0x18) = c;
            func_800B4230_avsz3();
            func_800B4230_Link(ot, depth, (u32*)prim, 6);
            rgb = *(u32*)(face - 0xC);
            if (fog != 0) {
                func_800B4230_lwc2(21, face - 0x8);
                func_800B4230_lwc2(20, face - 0x4);
                func_800B4230_mtc2(rgb, 22);
                func_800B4230_mtc2(rgb, 6);
                func_800B4230_mtc2(fog & 0x7FFF, 8);
                func_800B4230_dpct();
                func_800B4230_mfc2(rgb, 22);
                func_800B4230_swc2(20, prim + 0x14);
                func_800B4230_swc2(21, prim + 0x0C);
            } else {
                *(u32*)(prim + 0x0C) = *(u32*)(face - 0x8);
                *(u32*)(prim + 0x14) = *(u32*)(face - 0x4);
            }
            *(u32*)(prim + 0x04) = rgb | semi;
            prim += 0x1C;
            drawn += 1;
        } while (n-- != 0);
    }

    // shaded quads (POLY_G4)
    n = *(s32*)face;
    face += 4;
    seen += n * 2;
    if (n != 0) {
        n--;
        do {
            func_800B4230_Load3(vtx, (s16*)face);
            face += 0x18;
            func_800B4230_rtpt();
            func_800B4230_cfc2(gte, 31);
            func_800B4230_nclip();
            if (gte & 0x60000) continue; // depth saturated or division overflow
            func_800B4230_mfc2(gte, 24);
            if ((gte == 0 && fog != 0) || (gte ^ mirror) < 0) continue;
            func_800B4230_mfc2(a, 12);
            func_800B4230_mfc2(b, 13);
            func_800B4230_mfc2(c, 14);
            func_800B4230_Load1(vtx, *(s16*)(face - 0x12));
            func_800B4230_rtps();
            func_800B4230_mfc2(d, 14);
            if (func_800B4230_ClipQuad(a, b, c, d)) continue;
            *(u32*)(prim + 0x08) = a;
            *(u32*)(prim + 0x10) = b;
            *(u32*)(prim + 0x18) = c;
            *(u32*)(prim + 0x20) = d;
            func_800B4230_avsz4();
            func_800B4230_Link(ot, depth, (u32*)prim, 8);
            rgb = *(u32*)(face - 0x10);
            if (fog != 0) {
                func_800B4230_lwc2(21, face - 0xC);
                func_800B4230_lwc2(20, face - 0x8);
                func_800B4230_mtc2(rgb, 22);
                func_800B4230_mtc2(rgb, 6);
                func_800B4230_mtc2(fog & 0x7FFF, 8);
                func_800B4230_dpct();
                func_800B4230_mfc2(rgb, 22);
                func_800B4230_swc2(20, prim + 0x14);
                func_800B4230_swc2(21, prim + 0x0C);
                func_800B4230_lwc2(6, face - 0x4);
                func_800B4230_mtc2(fog & 0x7FFF, 8);
                func_800B4230_dpcs();
                func_800B4230_swc2(22, prim + 0x1C);
            } else {
                *(u32*)(prim + 0x0C) = *(u32*)(face - 0xC);
                *(u32*)(prim + 0x14) = *(u32*)(face - 0x8);
                *(u32*)(prim + 0x1C) = *(u32*)(face - 0x4);
            }
            *(u32*)(prim + 0x04) = rgb | semi;
            prim += 0x24;
            drawn += 2;
        } while (n-- != 0);
    }

    if (seenOut != 0) {
        *seenOut += seen;
        *drawnOut += drawn;
    }
    return prim;
}
