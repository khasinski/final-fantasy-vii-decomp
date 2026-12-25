#include "common.h"

// Draws a model: textured then shaded triangles and quads, with mirroring (flags 1/2/4),
// screen clipping and depth cueing.
// PsyQ inline_c style wrappers, one GTE access each (gcc and maspsx do not know the
// coprocessor delay slots, so the nops are part of the wrapper).
#define func_800D2E4C_mfc2(v, r) __asm__ volatile("mfc2 %0,$" #r ";nop" : "=r"(v))
#define func_800D2E4C_cfc2(v, r) __asm__ volatile("cfc2 %0,$" #r ";nop" : "=r"(v))
#define func_800D2E4C_mtc2(v, r) __asm__ volatile("mtc2 %0,$" #r : : "r"(v))
#define func_800D2E4C_ctc2(v, r) __asm__ volatile("ctc2 %0,$" #r : : "r"(v))
#define func_800D2E4C_lwc2(r, p) __asm__ volatile("lwc2 $" #r ",0(%0)" : : "r"(p) : "memory")
#define func_800D2E4C_swc2(r, p) __asm__ volatile("swc2 $" #r ",0(%0)" : : "r"(p) : "memory")
#define func_800D2E4C_rtps() __asm__ volatile("nop;nop;.word 0x4A180001")
#define func_800D2E4C_rtpt() __asm__ volatile("nop;nop;.word 0x4A280030")
#define func_800D2E4C_nclip() __asm__ volatile("nop;nop;.word 0x4B400006")
#define func_800D2E4C_avsz3() __asm__ volatile("nop;nop;.word 0x4B58002D")
#define func_800D2E4C_avsz4() __asm__ volatile("nop;nop;.word 0x4B68002E")
#define func_800D2E4C_dpcs() __asm__ volatile("nop;nop;.word 0x4A780010")
#define func_800D2E4C_dpct() __asm__ volatile("nop;nop;.word 0x4AF8002A")

// The clip helpers of the original (reached with jal, they leave through `jr $at` into
// the loop tail when the face is off screen): true when every x or every y is past the
// same screen edge (320 x 166).
static inline s32 func_800D2E4C_ClipTri(s32 a, s32 b, s32 c) {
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

static inline s32 func_800D2E4C_ClipQuad(s32 a, s32 b, s32 c, s32 d) {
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
static inline void func_800D2E4C_Link(u32* ot, s32 shift, u32* prim, u32 words) {
    s32 otz;

    func_800D2E4C_mfc2(otz, 7);
    ot += otz >> shift;
    prim[0] = (*ot & 0xFFFFFF) | (words << 24);
    *ot = (u32)prim & 0xFFFFFF;
}

static inline void func_800D2E4C_Load3(u8* vtx, s16* face) {
    u8* p;

    p = vtx + face[0];
    func_800D2E4C_lwc2(0, p);
    func_800D2E4C_lwc2(1, p + 4);
    p = vtx + face[1];
    func_800D2E4C_lwc2(2, p);
    func_800D2E4C_lwc2(3, p + 4);
    p = vtx + face[2];
    func_800D2E4C_lwc2(4, p);
    func_800D2E4C_lwc2(5, p + 4);
}

static inline void func_800D2E4C_Load1(u8* vtx, s32 ofs) {
    u8* p;

    p = vtx + ofs;
    func_800D2E4C_lwc2(0, p);
    func_800D2E4C_lwc2(1, p + 4);
}

typedef struct {
    /* 0x00 */ s32* model; // offset of the face lists, then the vertices
    /* 0x04 */ s32 flags;
    /* 0x08 */ u16 uvAdd;
    /* 0x0A */ u16 color; // grey level, or the depth cue factor with flag 0x80
    /* 0x0C */ u16 tpage;
    /* 0x0E */ u16 clutAdd;
} func_800D2E4C_Desc;
extern u16 func_800D2E4C_stats[2] __asm__("g_BattleTrianglesTested"); // faces seen, faces drawn
void func_800D2E4C_FlipX(void) __asm__("BattleModelFlipR11R21R31");
void func_800D2E4C_FlipY(void) __asm__("BattleModelFlipR12R22R32");
void func_800D2E4C_FlipZ(void) __asm__("BattleModelFlipR13R23R33");

// Texture page and colour of a flat face. attr is its last (triangle: fourth) halfword:
// grey level in the low byte, page/blend bits in the high one.
static inline void func_800D2E4C_Shade(u8* prim, s32 flags, u32 color, u32 tpage, s32 attr, u32 code) {
    u32 c;
    u32 grey;
    u32 fog;
    u32 blend;

    blend = 0;
    if (flags & 0x40) {
        *(u16*)(prim + 0x16) = (((u32)attr >> 8) & 0x19F) + tpage;
    } else {
        *(u16*)(prim + 0x16) = tpage;
        if (flags & 0x100) blend = (attr & 0xFF00) << 16;
    }
    if (flags & 0x80) {
        grey = attr & 0xFF;
        c = (color & 0xFF000000) | code | grey | (grey << 8) | (grey << 16);
        fog = color & 0xFFFF;
        if (!(flags & 0x10) && fog != 0) {
            func_800D2E4C_mtc2(fog, 8);
            func_800D2E4C_mtc2(c, 6);
            func_800D2E4C_dpcs();
            func_800D2E4C_mfc2(c, 22);
            // The original also ORs the high half of color in (the quads' copy reads the
            // wrong register, s1); the bits are already in the code byte dpcs passes on.
        }
    } else {
        c = code | color;
    }
    *(u32*)(prim + 0x04) = c | blend;
}

void* func_800D2E4C_c(func_800D2E4C_Desc* desc, u32* ot, s32 depth, u8* prim) __asm__("BattleModelAddPrims");
void* func_800D2E4C_c(func_800D2E4C_Desc* desc, u32* ot, s32 depth, u8* prim) {
    s32 a, b, c, d;
    s32 n;
    s32 gte;
    u8* vtx;
    u8* face;
    s32 flags;
    u32 color;
    u32 uvAdd;
    u32 clutAdd;
    u32 tpage;
    u32 uv;
    s32 mirror;
    s32 seen;
    s32 drawn;
    u32 fog;
    u32 rgb;

    seen = func_800D2E4C_stats[0];
    drawn = func_800D2E4C_stats[1];
    flags = desc->flags;
    uvAdd = desc->uvAdd;
    color = desc->color;
    tpage = desc->tpage;
    clutAdd = desc->clutAdd << 16;
    if (!(flags & 0x80)) color |= (color << 8) | (color << 16);
    if (flags & 8) color |= 0x02000000; // semi-transparent
    depth = 14 - depth;
    vtx = (u8*)(desc->model + 1);
    face = vtx + *desc->model;
    mirror = 0;
    if (flags & 1) {
        func_800D2E4C_FlipX();
        mirror = ~mirror;
    }
    if (flags & 2) {
        func_800D2E4C_FlipY();
        mirror = ~mirror;
    }
    if (flags & 4) {
        func_800D2E4C_FlipZ();
        mirror = ~mirror;
    }
    if (!(flags & 0x40)) tpage += ((s16*)face)[1] & 0x19F;

    // textured triangles (POLY_FT3)
    n = ((s16*)face)[0];
    face += 4;
    seen += n;
    if (n != 0) {
        n--;
        do {
            func_800D2E4C_Load3(vtx, (s16*)face);
            face += 0x10;
            func_800D2E4C_rtpt();
            func_800D2E4C_cfc2(gte, 31);
            func_800D2E4C_nclip();
            if (gte & 0x60000) continue; // depth saturated or division overflow
            if (!(flags & 0x20)) {
                func_800D2E4C_mfc2(gte, 24);
                if (gte == 0 || (gte ^ mirror) < 0) continue;
            }
            func_800D2E4C_mfc2(a, 12);
            func_800D2E4C_mfc2(b, 13);
            func_800D2E4C_mfc2(c, 14);
            if (func_800D2E4C_ClipTri(a, b, c)) continue;
            *(u32*)(prim + 0x08) = a;
            *(u32*)(prim + 0x10) = b;
            *(u32*)(prim + 0x18) = c;
            func_800D2E4C_avsz3();
            func_800D2E4C_Link(ot, depth, (u32*)prim, 7);
            uv = *(u32*)(face - 0x8) + clutAdd + uvAdd;
            *(u32*)(prim + 0x0C) = uv;
            *(u16*)(prim + 0x14) = *(s16*)(face - 0x4) + uvAdd;
            *(u16*)(prim + 0x1C) = *(s16*)(face - 0x2) + uvAdd;
            func_800D2E4C_Shade(prim, flags, color, tpage, *(s16*)(face - 0xA), 0x24000000);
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
            func_800D2E4C_Load3(vtx, (s16*)face);
            face += 0x14;
            func_800D2E4C_rtpt();
            func_800D2E4C_cfc2(gte, 31);
            func_800D2E4C_nclip();
            if (gte & 0x60000) continue; // depth saturated or division overflow
            if (!(flags & 0x20)) {
                func_800D2E4C_mfc2(gte, 24);
                if (gte != 0 && (gte ^ mirror) < 0) continue;
            }
            func_800D2E4C_mfc2(a, 12);
            func_800D2E4C_mfc2(b, 13);
            func_800D2E4C_mfc2(c, 14);
            func_800D2E4C_Load1(vtx, *(s16*)(face - 0xE));
            func_800D2E4C_rtps();
            func_800D2E4C_mfc2(d, 14);
            if (func_800D2E4C_ClipQuad(a, b, c, d)) continue;
            *(u32*)(prim + 0x08) = a;
            *(u32*)(prim + 0x10) = b;
            *(u32*)(prim + 0x18) = c;
            *(u32*)(prim + 0x20) = d;
            func_800D2E4C_avsz4();
            func_800D2E4C_Link(ot, depth, (u32*)prim, 9);
            uv = *(u32*)(face - 0xC) + clutAdd + uvAdd;
            *(u32*)(prim + 0x0C) = uv;
            *(u16*)(prim + 0x14) = *(s16*)(face - 0x8) + uvAdd;
            *(u16*)(prim + 0x1C) = *(s16*)(face - 0x6) + uvAdd;
            *(u16*)(prim + 0x24) = *(s16*)(face - 0x4) + uvAdd;
            func_800D2E4C_Shade(prim, flags, color, tpage, *(s16*)(face - 0x2), 0x2C000000);
            prim += 0x28;
            drawn += 2;
        } while (n-- != 0);
    }

    // shaded triangles (POLY_G3)
    n = ((s16*)face)[0];
    face += 4;
    seen += n;
    if (n != 0) {
        n--;
        do {
            func_800D2E4C_Load3(vtx, (s16*)face);
            face += 0x14;
            func_800D2E4C_rtpt();
            func_800D2E4C_cfc2(gte, 31);
            func_800D2E4C_nclip();
            if (gte & 0x60000) continue; // depth saturated or division overflow
            if (!(flags & 0x20)) {
                func_800D2E4C_mfc2(gte, 24);
                if (gte == 0 || (gte ^ mirror) < 0) continue;
            }
            func_800D2E4C_mfc2(a, 12);
            func_800D2E4C_mfc2(b, 13);
            func_800D2E4C_mfc2(c, 14);
            if (func_800D2E4C_ClipTri(a, b, c)) continue;
            *(u32*)(prim + 0x08) = a;
            *(u32*)(prim + 0x10) = b;
            *(u32*)(prim + 0x18) = c;
            func_800D2E4C_avsz3();
            func_800D2E4C_Link(ot, depth, (u32*)prim, 6);
            fog = color & 0xFFFF;
            if (fog != 0) {
                rgb = *(u32*)(face - 0xC);
                func_800D2E4C_lwc2(21, face - 0x8);
                func_800D2E4C_lwc2(20, face - 0x4);
                func_800D2E4C_mtc2(rgb, 22);
                func_800D2E4C_mtc2(rgb, 6);
                func_800D2E4C_mtc2(fog, 8);
                func_800D2E4C_dpct();
                func_800D2E4C_mfc2(rgb, 22);
                func_800D2E4C_swc2(20, prim + 0x14);
                func_800D2E4C_swc2(21, prim + 0x0C);
                *(u32*)(prim + 0x04) = rgb | ((color >> 16) << 16);
            } else {
                *(u32*)(prim + 0x04) = *(u32*)(face - 0xC) | color;
                *(u32*)(prim + 0x0C) = *(u32*)(face - 0x8);
                *(u32*)(prim + 0x14) = *(u32*)(face - 0x4);
            }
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
            func_800D2E4C_Load3(vtx, (s16*)face);
            face += 0x18;
            func_800D2E4C_rtpt();
            func_800D2E4C_cfc2(gte, 31);
            func_800D2E4C_nclip();
            if (gte & 0x60000) continue; // depth saturated or division overflow
            if (!(flags & 0x20)) {
                func_800D2E4C_mfc2(gte, 24);
                if (gte != 0 && (gte ^ mirror) < 0) continue;
            }
            func_800D2E4C_mfc2(a, 12);
            func_800D2E4C_mfc2(b, 13);
            func_800D2E4C_mfc2(c, 14);
            func_800D2E4C_Load1(vtx, *(s16*)(face - 0x12));
            func_800D2E4C_rtps();
            func_800D2E4C_mfc2(d, 14);
            if (func_800D2E4C_ClipQuad(a, b, c, d)) continue;
            *(u32*)(prim + 0x08) = a;
            *(u32*)(prim + 0x10) = b;
            *(u32*)(prim + 0x18) = c;
            *(u32*)(prim + 0x20) = d;
            func_800D2E4C_avsz4();
            func_800D2E4C_Link(ot, depth, (u32*)prim, 8);
            fog = color & 0xFFFF;
            if (fog != 0) {
                rgb = *(u32*)(face - 0x10);
                func_800D2E4C_lwc2(21, face - 0xC);
                func_800D2E4C_lwc2(20, face - 0x8);
                func_800D2E4C_mtc2(rgb, 22);
                func_800D2E4C_mtc2(rgb, 6);
                func_800D2E4C_mtc2(fog, 8);
                func_800D2E4C_dpct();
                func_800D2E4C_mfc2(rgb, 22);
                func_800D2E4C_swc2(20, prim + 0x14);
                func_800D2E4C_swc2(21, prim + 0x0C);
                *(u32*)(prim + 0x04) = rgb | ((color >> 16) << 16);
                func_800D2E4C_lwc2(6, face - 0x4);
                func_800D2E4C_mtc2(fog, 8);
                func_800D2E4C_dpcs();
                func_800D2E4C_swc2(22, prim + 0x1C);
            } else {
                *(u32*)(prim + 0x04) = *(u32*)(face - 0x10) | color;
                *(u32*)(prim + 0x0C) = *(u32*)(face - 0xC);
                *(u32*)(prim + 0x14) = *(u32*)(face - 0x8);
                *(u32*)(prim + 0x1C) = *(u32*)(face - 0x4);
            }
            prim += 0x24;
            drawn += 2;
        } while (n-- != 0);
    }

    func_800D2E4C_stats[0] = seen;
    func_800D2E4C_stats[1] = drawn;
    return prim;
}
