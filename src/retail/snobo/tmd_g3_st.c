//! PSYQ=3.3

#include <common.h>
#include <libgte.h>
#include <libgpu.h>
#include <inline_o.h>

#ifndef gte_ldsxy3
#define gte_ldsxy3(r0, r1, r2)                                                                                         \
    {                                                                                                                  \
        __asm__ volatile("move  $12,%0" : : "r"(r0) : "$12", "$13", "$14", "$15", "memory");                           \
        __asm__ volatile("move  $13,%0" : : "r"(r1) : "$12", "$13", "$14", "$15", "memory");                           \
        __asm__ volatile("move  $14,%0" : : "r"(r2) : "$12", "$13", "$14", "$15", "memory");                           \
        __asm__ volatile("mtc2  $12,$12" : : : "$12", "$13", "$14", "$15", "memory");                                  \
        __asm__ volatile("mtc2  $14,$14" : : : "$12", "$13", "$14", "$15", "memory");                                  \
        __asm__ volatile("mtc2  $13,$13" : : : "$12", "$13", "$14", "$15", "memory");                                  \
    }
#endif

#ifndef gte_ldsz3
#define gte_ldsz3(r0, r1, r2)                                                                                          \
    {                                                                                                                  \
        __asm__ volatile("move  $12,%0" : : "r"(r0) : "$12", "$13", "$14", "$15", "memory");                           \
        __asm__ volatile("move  $13,%0" : : "r"(r1) : "$12", "$13", "$14", "$15", "memory");                           \
        __asm__ volatile("move  $14,%0" : : "r"(r2) : "$12", "$13", "$14", "$15", "memory");                           \
        __asm__ volatile("mtc2  $12,$17" : : : "$12", "$13", "$14", "$15", "memory");                                  \
        __asm__ volatile("mtc2  $13,$18" : : : "$12", "$13", "$14", "$15", "memory");                                  \
        __asm__ volatile("mtc2  $14,$19" : : : "$12", "$13", "$14", "$15", "memory");                                  \
    }
#endif

typedef struct {
    /* 0x000 */ u8 pad000[0x08];
    /* 0x008 */ u_long* ot;
    /* 0x00C */ u8 pad00C[0x04];
    /* 0x010 */ u32 flags;
    /* 0x014 */ u32 xy[84];
    /* 0x164 */ u32 z[84];
    /* 0x2B4 */ u8 pad2B4[0x08];
    /* 0x2BC */ s32 otz;
    /* 0x2C0 */ u8 pad2C0[0x0C];
    /* 0x2CC */ void* prim;
} SnoboTmdCtx;

typedef struct {
    /* 0x00 */ u32 pad00;
    /* 0x04 */ u32 rgb0;
    /* 0x08 */ u32 rgb1;
    /* 0x0C */ u32 rgb2;
    /* 0x10 */ u16 v0;
    /* 0x12 */ u16 v1;
    /* 0x14 */ u16 v2;
    /* 0x16 */ u16 pad16;
} SnoboTmdG3;

void SnoboDrawTmdG3SemiTrans(SnoboTmdCtx* ctx, SnoboTmdG3* tmd, s32 count) {
    u32* xyBuf;
    u32* zBuf;
    u32 tpageCode;
    POLY_G3* prim;

    xyBuf = ctx->xy;
    zBuf = ctx->z;
    prim = ctx->prim;
    tpageCode = 0xE1000200 | ((ctx->flags & 3) << 5);

    while (--count != -1) {
        u32 v0 = tmd->v0;
        u32 v2 = tmd->v2;
        u32 v1 = tmd->v1;

        gte_ldsxy3(xyBuf[v0], xyBuf[v1], xyBuf[v2]);
        gte_nclip();
        gte_stopz(&ctx->otz);
        if (ctx->otz > 0) {
            gte_ldsz3(zBuf[v0], zBuf[v1], zBuf[v2]);
            gte_avsz3();
            gte_stotz(&ctx->otz);
            if ((u32)(ctx->otz - 1) < 4095) {
                DR_TPAGE* tp;

                prim->tag = 0x06000000;
                *(u32*)&prim->x0 = xyBuf[v0];
                *(u32*)&prim->x1 = xyBuf[v1];
                *(u32*)&prim->x2 = xyBuf[v2];
                *(u32*)&prim->r0 = tmd->rgb0 | 0x02000000;
                *(u32*)&prim->r1 = tmd->rgb1;
                *(u32*)&prim->r2 = tmd->rgb2;
                addPrim(&ctx->ot[ctx->otz], prim);
                prim++;

                tp = (DR_TPAGE*)prim;
                tp->tag = 0x01000000;
                tp->code[0] = tpageCode;
                addPrim(&ctx->ot[ctx->otz], tp);
                prim = (POLY_G3*)(tp + 1);
            }
        }
        tmd++;
    }
    ctx->prim = prim;
}
