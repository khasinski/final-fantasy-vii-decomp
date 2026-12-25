#include "common.h"

// Projects one flat sprite (POLY_FT4) described by a BattleSpriteDesc and links it.
// PsyQ inline_c style wrappers, one GTE access each (gcc and maspsx do not know the
// coprocessor delay slots, so the nops are part of the wrapper).
#define BattleEffectSpriteAdd_mfc2(v, r) __asm__ volatile("mfc2 %0,$" #r ";nop" : "=r"(v))
#define BattleEffectSpriteAdd_cfc2(v, r) __asm__ volatile("cfc2 %0,$" #r ";nop" : "=r"(v))
#define BattleEffectSpriteAdd_mtc2(v, r) __asm__ volatile("mtc2 %0,$" #r : : "r"(v))
#define BattleEffectSpriteAdd_ctc2(v, r) __asm__ volatile("ctc2 %0,$" #r : : "r"(v))
#define BattleEffectSpriteAdd_lwc2(r, p) __asm__ volatile("lwc2 $" #r ",0(%0)" : : "r"(p) : "memory")
#define BattleEffectSpriteAdd_swc2(r, p) __asm__ volatile("swc2 $" #r ",0(%0)" : : "r"(p) : "memory")
#define BattleEffectSpriteAdd_rtpt() __asm__ volatile("nop;nop;.word 0x4A280030")
#define BattleEffectSpriteAdd_rtps() __asm__ volatile("nop;nop;.word 0x4A180001")

typedef struct { u32 pos, size, color, clutTpage; } BattleEffectSpriteAdd_Desc;
void* BattleEffectSpriteAdd_c(BattleEffectSpriteAdd_Desc* desc, u32* ot, s32 depth, u8* prim) __asm__("BattleEffectSpriteAdd");
void* BattleEffectSpriteAdd_c(BattleEffectSpriteAdd_Desc* desc, u32* ot, s32 depth, u8* prim) {
    u32 a, b, c, d;
    u32 size;
    u32 uv;
    s32 trz;

    size = desc->size;
    a = (desc->pos & 0x1FFF1FFF) << 3;
    b = ((size & 0xFF0000) >> 13) + a;
    c = (size & 0xFF000000) >> 5;
    d = b + c;
    c += a;
    BattleEffectSpriteAdd_mtc2(a, 0);
    BattleEffectSpriteAdd_mtc2(0, 1);
    BattleEffectSpriteAdd_mtc2(b, 2);
    BattleEffectSpriteAdd_mtc2(0, 3);
    BattleEffectSpriteAdd_mtc2(c, 4);
    BattleEffectSpriteAdd_mtc2(0, 5);
    BattleEffectSpriteAdd_rtpt();
    BattleEffectSpriteAdd_cfc2(trz, 7); // the whole sprite is sorted by the matrix translation
    if (trz > 0) {
        ot += trz >> (16 - depth);
        *(u32*)prim = (*ot & 0xFFFFFF) | 0x09000000;
        *ot = (u32)prim & 0xFFFFFF;
        BattleEffectSpriteAdd_mfc2(a, 12);
        BattleEffectSpriteAdd_mfc2(b, 13);
        BattleEffectSpriteAdd_mfc2(c, 14);
        if (a == b) b += 1; // never thinner than one pixel
        if (a == c) c += 0x10000;
        *(u32*)(prim + 0x08) = a;
        *(u32*)(prim + 0x10) = b;
        *(u32*)(prim + 0x18) = c;
        BattleEffectSpriteAdd_mtc2(d, 0);
        BattleEffectSpriteAdd_mtc2(0, 1);
        BattleEffectSpriteAdd_rtps();
        BattleEffectSpriteAdd_swc2(14, prim + 0x20);
        uv = size >> 16;
        *(u16*)(prim + 0x0C) = size;
        *(u16*)(prim + 0x14) = size + (uv & 0xFF);
        *(u16*)(prim + 0x1C) = size + (uv & 0xFF00);
        *(u16*)(prim + 0x24) = size + uv;
        *(u32*)(prim + 0x04) = desc->color;
        *(u16*)(prim + 0x16) = desc->clutTpage;
        *(u16*)(prim + 0x0E) = desc->clutTpage >> 16;
        prim += 0x28;
    }
    return prim;
}
