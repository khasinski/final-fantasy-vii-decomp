//! PSYQ=3.5

#include <common.h>
#include <libgte.h>
#include <libgpu.h>
#include <inline_o.h>

#ifndef gte_stsz3c
#define gte_stsz3c(r1)                                                                                                 \
    {                                                                                                                  \
        __asm__ volatile("move  $12,%0" : : "r"(r1) : "$12", "$13", "$14", "$15", "memory");                           \
        __asm__ volatile("swc2  $17,0($12)" : : : "$12", "$13", "$14", "$15", "memory");                               \
        __asm__ volatile("swc2  $18,4($12)" : : : "$12", "$13", "$14", "$15", "memory");                               \
        __asm__ volatile("swc2  $19,8($12)" : : : "$12", "$13", "$14", "$15", "memory");                               \
    }
#endif

typedef struct {
    /* 0x00 */ SVECTOR* verts;
    /* 0x04 */ s32 nVerts;
    /* 0x08 */ void* norms;
    /* 0x0C */ s32 nNorms;
    /* 0x10 */ void* prims;
    /* 0x14 */ s32 nPrims;
    /* 0x18 */ s32 scale;
} SnoboTmdObj;

typedef struct {
    /* 0x00 */ u32 pad00[3];
    /* 0x0C */ SnoboTmdObj objs[1];
} SnoboTmdHeader;

typedef struct {
    /* 0x000 */ SnoboTmdHeader* tmdData;
    /* 0x004 */ s32 objIdx;
    /* 0x008 */ u_long* ot;
    /* 0x00C */ u16 drawMode;
    /* 0x00E */ u16 pad00E;
    /* 0x010 */ u32 flags;
    /* 0x014 */ u32 xy[84];
    /* 0x164 */ u32 z[84];
} SnoboTmdCtx;

extern void (*g_SnoboTmdDrawFuncs[])(SnoboTmdCtx*, void*, s32);

void SnoboDrawTmdObject(SnoboTmdCtx* ctx) {
    SnoboTmdHeader* hdr;
    SnoboTmdObj* obj;
    SVECTOR* v;
    s32 nVerts;
    u32* xyDst;
    u32* zDst;

    xyDst = ctx->xy;
    zDst = ctx->z;
    hdr = (SnoboTmdHeader*)((u8*)ctx->tmdData + ctx->objIdx * sizeof(SnoboTmdObj));
    obj = &hdr->objs[0];
    nVerts = hdr->objs[0].nVerts;
    v = hdr->objs[0].verts;
    if (nVerts >= 85) {
        return;
    }
    gte_ldv3(&v[0], &v[1], &v[2]);
    gte_rtpt();
    gte_stsxy3(&xyDst[0], &xyDst[1], &xyDst[2]);
    xyDst += 3;
    gte_stsz3c(zDst);
    while ((nVerts -= 3) > 0) {
        v += 3;
        zDst += 3;
        gte_ldv3(&v[0], &v[1], &v[2]);
        gte_rtpt();
        gte_stsxy3(&xyDst[0], &xyDst[1], &xyDst[2]);
        xyDst += 3;
        gte_stsz3c(zDst);
    }
    g_SnoboTmdDrawFuncs[ctx->drawMode](ctx, obj->prims, obj->nPrims);
}
