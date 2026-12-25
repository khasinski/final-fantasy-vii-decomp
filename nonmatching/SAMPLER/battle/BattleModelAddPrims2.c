#include "common.h"

// Draws a model: textured triangles and quads (PREVIEWS func_800D2E4C is the later form).
// PsyQ inline_c style wrappers, one GTE access each (gcc and maspsx do not know the
// coprocessor delay slots, so the nops are part of the wrapper).
#define func_800B92D0_mfc2(v, r) __asm__ volatile("mfc2 %0,$" #r ";nop" : "=r"(v))
#define func_800B92D0_cfc2(v, r) __asm__ volatile("cfc2 %0,$" #r ";nop" : "=r"(v))
#define func_800B92D0_mtc2(v, r) __asm__ volatile("mtc2 %0,$" #r : : "r"(v))
#define func_800B92D0_ctc2(v, r) __asm__ volatile("ctc2 %0,$" #r : : "r"(v))
#define func_800B92D0_lwc2(r, p) __asm__ volatile("lwc2 $" #r ",0(%0)" : : "r"(p) : "memory")
#define func_800B92D0_swc2(r, p) __asm__ volatile("swc2 $" #r ",0(%0)" : : "r"(p) : "memory")
#define func_800B92D0_rtps() __asm__ volatile("nop;nop;.word 0x4A180001")
#define func_800B92D0_rtpt() __asm__ volatile("nop;nop;.word 0x4A280030")
#define func_800B92D0_nclip() __asm__ volatile("nop;nop;.word 0x4B400006")
#define func_800B92D0_avsz3() __asm__ volatile("nop;nop;.word 0x4B58002D")
#define func_800B92D0_avsz4() __asm__ volatile("nop;nop;.word 0x4B68002E")
#define func_800B92D0_dpcs() __asm__ volatile("nop;nop;.word 0x4A780010")

// The clip helpers of the original (reached with jal, they leave through `jr $at` into
// the loop tail when the face is off screen): true when every x or every y is past the
// same screen edge (320 x 166).
static inline s32 func_800B92D0_ClipTri(s32 a, s32 b, s32 c) {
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

static inline s32 func_800B92D0_ClipQuad(s32 a, s32 b, s32 c, s32 d) {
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
static inline void func_800B92D0_Link(u32* ot, s32 shift, u32* prim, u32 words) {
    s32 otz;

    func_800B92D0_mfc2(otz, 7);
    ot += otz >> shift;
    prim[0] = (*ot & 0xFFFFFF) | (words << 24);
    *ot = (u32)prim & 0xFFFFFF;
}

static inline void func_800B92D0_Load3(u8* vtx, s16* face) {
    u8* p;

    p = vtx + face[0];
    func_800B92D0_lwc2(0, p);
    func_800B92D0_lwc2(1, p + 4);
    p = vtx + face[1];
    func_800B92D0_lwc2(2, p);
    func_800B92D0_lwc2(3, p + 4);
    p = vtx + face[2];
    func_800B92D0_lwc2(4, p);
    func_800B92D0_lwc2(5, p + 4);
}

static inline void func_800B92D0_Load1(u8* vtx, s32 ofs) {
    u8* p;

    p = vtx + ofs;
    func_800B92D0_lwc2(0, p);
    func_800B92D0_lwc2(1, p + 4);
}

typedef struct {
    /* 0x00 */ s32* model; // offset of the face lists, then the vertices
    /* 0x04 */ s32 flags;
    /* 0x08 */ u16 uvAdd;
    /* 0x0A */ u16 color; // grey level, or the depth cue factor with flag 0x80
    /* 0x0C */ u16 tpage;
    /* 0x0E */ u16 clutAdd;
} func_800B92D0_Desc;

// Texture page and colour of a flat face. attr is its last (triangle: fourth) halfword:
// grey level in the low byte, page/blend bits in the high one.
static inline void func_800B92D0_Shade(u8* prim, s32 flags, u32 color, u32 tpage, s32 attr, u32 code) {
    u32 c;
    u32 grey;
    u32 fog;

    if (flags & 0x40) {
        *(u16*)(prim + 0x16) = (((u32)attr >> 8) & 0x1F) + tpage;
    } else {
        *(u16*)(prim + 0x16) = tpage;
    }
    if (flags & 0x80) {
        grey = attr & 0xFF;
        c = (color & 0xFF000000) | code | grey | (grey << 8) | (grey << 16);
        fog = color & 0xFFFF;
        if (fog != 0) {
            func_800B92D0_mtc2(fog, 8);
            func_800B92D0_mtc2(c, 6);
            func_800B92D0_dpcs();
            func_800B92D0_swc2(22, prim + 0x04);
            return;
        }
    } else {
        c = code | color;
    }
    *(u32*)(prim + 0x04) = c;
}

void* func_800B92D0_c(func_800B92D0_Desc* desc, u32* ot, s32 depth, u8* prim) __asm__("BattleModelAddPrims2");
void* func_800B92D0_c(func_800B92D0_Desc* desc, u32* ot, s32 depth, u8* prim) {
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
    if (!(flags & 0x40)) tpage += ((s16*)face)[1] & 0x1F;

    // textured triangles (POLY_FT3)
    n = ((s16*)face)[0];
    face += 4;
    if (n != 0) {
        n--;
        do {
            func_800B92D0_Load3(vtx, (s16*)face);
            face += 0x10;
            func_800B92D0_rtpt();
            func_800B92D0_cfc2(gte, 31);
            func_800B92D0_nclip();
            if (gte & 0x60000) continue; // depth saturated or division overflow
            if (!(flags & 0x20)) {
                func_800B92D0_mfc2(gte, 24);
                if (gte <= 0) continue;
            }
            func_800B92D0_mfc2(a, 12);
            func_800B92D0_mfc2(b, 13);
            func_800B92D0_mfc2(c, 14);
            if (func_800B92D0_ClipTri(a, b, c)) continue;
            *(u32*)(prim + 0x08) = a;
            *(u32*)(prim + 0x10) = b;
            *(u32*)(prim + 0x18) = c;
            func_800B92D0_avsz3();
            func_800B92D0_Link(ot, depth, (u32*)prim, 7);
            uv = *(u32*)(face - 0x8) + clutAdd + uvAdd;
            *(u32*)(prim + 0x0C) = uv;
            *(u16*)(prim + 0x14) = *(s16*)(face - 0x4) + uvAdd;
            *(u16*)(prim + 0x1C) = *(s16*)(face - 0x2) + uvAdd;
            func_800B92D0_Shade(prim, flags, color, tpage, *(s16*)(face - 0xA), 0x24000000);
            prim += 0x20;
        } while (n-- != 0);
    }

    // textured quads (POLY_FT4)
    n = *(s32*)face;
    face += 4;
    if (n != 0) {
        n--;
        do {
            func_800B92D0_Load3(vtx, (s16*)face);
            face += 0x14;
            func_800B92D0_rtpt();
            func_800B92D0_cfc2(gte, 31);
            func_800B92D0_nclip();
            if (gte & 0x60000) continue; // depth saturated or division overflow
            if (!(flags & 0x20)) {
                func_800B92D0_mfc2(gte, 24);
                if (gte <= 0) continue;
            }
            func_800B92D0_mfc2(a, 12);
            func_800B92D0_mfc2(b, 13);
            func_800B92D0_mfc2(c, 14);
            func_800B92D0_Load1(vtx, *(s16*)(face - 0xE));
            func_800B92D0_rtps();
            func_800B92D0_mfc2(d, 14);
            if (func_800B92D0_ClipQuad(a, b, c, d)) continue;
            *(u32*)(prim + 0x08) = a;
            *(u32*)(prim + 0x10) = b;
            *(u32*)(prim + 0x18) = c;
            *(u32*)(prim + 0x20) = d;
            func_800B92D0_avsz4();
            func_800B92D0_Link(ot, depth, (u32*)prim, 9);
            uv = *(u32*)(face - 0xC) + clutAdd + uvAdd;
            *(u32*)(prim + 0x0C) = uv;
            *(u16*)(prim + 0x14) = *(s16*)(face - 0x8) + uvAdd;
            *(u16*)(prim + 0x1C) = *(s16*)(face - 0x6) + uvAdd;
            *(u16*)(prim + 0x24) = *(s16*)(face - 0x4) + uvAdd;
            func_800B92D0_Shade(prim, flags, color, tpage, *(s16*)(face - 0x2), 0x2C000000);
            prim += 0x28;
        } while (n-- != 0);
    }
    return prim;
}
