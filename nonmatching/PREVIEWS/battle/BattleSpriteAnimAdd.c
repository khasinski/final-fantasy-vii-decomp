#include "common.h"

// Draws one frame of an animated sprite: a list of POLY_FT4 sprites. Bit 15 of the frame
// number turns on a clut offset.
// PsyQ inline_c style wrappers, one GTE access each (gcc and maspsx do not know the
// coprocessor delay slots, so the nops are part of the wrapper).
#define func_800D5BDC_mfc2(v, r) __asm__ volatile("mfc2 %0,$" #r ";nop" : "=r"(v))
#define func_800D5BDC_cfc2(v, r) __asm__ volatile("cfc2 %0,$" #r ";nop" : "=r"(v))
#define func_800D5BDC_mtc2(v, r) __asm__ volatile("mtc2 %0,$" #r : : "r"(v))
#define func_800D5BDC_ctc2(v, r) __asm__ volatile("ctc2 %0,$" #r : : "r"(v))
#define func_800D5BDC_lwc2(r, p) __asm__ volatile("lwc2 $" #r ",0(%0)" : : "r"(p) : "memory")
#define func_800D5BDC_swc2(r, p) __asm__ volatile("swc2 $" #r ",0(%0)" : : "r"(p) : "memory")
#define func_800D5BDC_rtpt() __asm__ volatile("nop;nop;.word 0x4A280030")
#define func_800D5BDC_rtps() __asm__ volatile("nop;nop;.word 0x4A180001")

typedef struct { u8* frames; u32 color; u16 frame; u16 clutAdd; } func_800D5BDC_Desc;
typedef struct { u32 flags, pos, uv, clutTpage, size; } func_800D5BDC_Sprite;
void* func_800D5BDC_c(func_800D5BDC_Desc* desc, u32* ot, s32 depth, u8* prim) __asm__("BattleSpriteAnimAdd");
void* func_800D5BDC_c(func_800D5BDC_Desc* desc, u32* ot, s32 depth, u8* prim) {
    func_800D5BDC_Sprite* spr;
    u8* p;
    u32 a, b, c, d;
    u32 t;
    u32 flags;
    u32 color;
    s32 n;
    s32 trz;
    u32 clutAdd;

    color = desc->color;
    clutAdd = 0;
    n = desc->frame;
    if (n & 0x8000) {
        n &= 0x7FFF;
        clutAdd = desc->clutAdd;
    }
    p = desc->frames + 8;
    while (--n >= 0) { // skip the frames before it: s16 pad, s16 count, sprites
        p += 4 + ((s16*)p)[1] * sizeof(func_800D5BDC_Sprite);
    }
    n = ((s16*)p)[1];
    spr = (func_800D5BDC_Sprite*)(p + 4);
    if (--n < 0) return prim;
    func_800D5BDC_cfc2(trz, 7);
    if (trz <= 0) return prim;
    ot += trz >> (16 - depth);
    do {
        a = (spr->pos & 0x1FFF1FFF) << 3;
        b = ((spr->size & 0xFF) << 3) + a;
        c = (spr->size & 0xFF0000) << 3;
        d = (b + c) & 0xFFF8FFF8;
        c = (c + a) & 0xFFF8FFF8;
        b &= 0xFFF8FFF8;
        func_800D5BDC_mtc2(a, 0);
        func_800D5BDC_mtc2(0, 1);
        func_800D5BDC_mtc2(b, 2);
        func_800D5BDC_mtc2(0, 3);
        func_800D5BDC_mtc2(c, 4);
        func_800D5BDC_mtc2(0, 5);
        func_800D5BDC_rtpt();
        *(u32*)prim = (*ot & 0xFFFFFF) | 0x09000000;
        *ot = (u32)prim & 0xFFFFFF;
        func_800D5BDC_mfc2(a, 12);
        func_800D5BDC_mfc2(b, 13);
        func_800D5BDC_mfc2(c, 14);
        *(u32*)(prim + 0x08) = a;
        *(u32*)(prim + 0x10) = b;
        *(u32*)(prim + 0x18) = c;
        func_800D5BDC_mtc2(d, 0);
        func_800D5BDC_mtc2(0, 1);
        func_800D5BDC_rtps();
        func_800D5BDC_swc2(14, prim + 0x20);

        // a, b: left u and top v; c, d: right u and bottom v
        flags = spr->flags;
        a = spr->uv;
        c = spr->size;
        if (flags & 0x200) c >>= 8; // texture size apart from the size on screen
        c &= 0xFF00FF;
        c += a;
        b = a >> 16;
        d = c >> 16;
        if (flags & 1) { // mirrored in x
            t = a;
            a = c - 1;
            c = t;
        }
        if (flags & 2) { // mirrored in y
            t = b;
            b = d - 1;
            d = t;
        }
        prim[0x0C] = a;
        prim[0x1C] = a;
        prim[0x0D] = b;
        prim[0x15] = b;
        prim[0x14] = c;
        prim[0x24] = c;
        prim[0x1D] = d;
        prim[0x25] = d;
        t = color;
        if (flags & 0x100) t |= 0x02000000;
        *(u32*)(prim + 0x04) = t;
        *(u16*)(prim + 0x16) = spr->clutTpage;
        *(u16*)(prim + 0x0E) = (spr->clutTpage >> 16) + clutAdd;
        spr++;
        prim += 0x28;
    } while (n-- > 0);
    return prim;
}
