//! PSYQ=3.3

#include <common.h>
#include <libgte.h>
#include <libgpu.h>
#include <inline_o.h>

#ifndef gte_SetFarColor
#define gte_SetFarColor(r0, r1, r2)                                                                                    \
    {                                                                                                                  \
        __asm__ volatile("move  $12,%0" : : "r"(r0) : "$12", "$13", "$14", "$15", "memory");                           \
        __asm__ volatile("move  $13,%0" : : "r"(r1) : "$12", "$13", "$14", "$15", "memory");                           \
        __asm__ volatile("move  $14,%0" : : "r"(r2) : "$12", "$13", "$14", "$15", "memory");                           \
        __asm__ volatile("sll   $12,$12,4" : : : "$12", "$13", "$14", "$15", "memory");                                \
        __asm__ volatile("sll   $13,$13,4" : : : "$12", "$13", "$14", "$15", "memory");                                \
        __asm__ volatile("sll   $14,$14,4" : : : "$12", "$13", "$14", "$15", "memory");                                \
        __asm__ volatile("ctc2  $12,$21" : : : "$12", "$13", "$14", "$15", "memory");                                  \
        __asm__ volatile("ctc2  $13,$22" : : : "$12", "$13", "$14", "$15", "memory");                                  \
        __asm__ volatile("ctc2  $14,$23" : : : "$12", "$13", "$14", "$15", "memory");                                  \
    }
#endif

typedef struct {
    /* 0x000 */ void* tmdData;
    /* 0x004 */ s32 objIdx;
    /* 0x008 */ u_long* ot;
    /* 0x00C */ u32 drawMode;
    /* 0x010 */ u32 flags;
    /* 0x014 */ u8 pad014[0x2B8];
    /* 0x2CC */ void* prim;
} SnoboTmdCtx;

typedef struct {
    /* 0x00 */ MATRIX mat;
    /* 0x20 */ s16 xformMode;
    /* 0x22 */ s16 objIdx;
    /* 0x24 */ u32 drawMode;
    /* 0x28 */ u32 flags;
} SnoboTmdQueueItem;

extern SnoboTmdQueueItem g_SnoboTmdQueue[];
extern s16 g_SnoboTmdQueueCount;

void SnoboDrawTmdObject(SnoboTmdCtx* ctx);

void* SnoboDrawTmdQueue(void* tmdData, u_long* ot, void* primBuf) {
    SnoboTmdCtx* ctx;
    SnoboTmdQueueItem* item;
    s32 count;

    ctx = (SnoboTmdCtx*)0x1F800000;
    gte_SetFarColor(0xFF, 0xFF, 0xFF);
    item = g_SnoboTmdQueue;
    count = g_SnoboTmdQueueCount;
    ctx->tmdData = tmdData;
    ctx->ot = ot;
    ctx->prim = primBuf;

    while (--count != -1) {
        ctx->objIdx = item->objIdx;
        ctx->drawMode = item->drawMode;
        ctx->flags = item->flags;
        switch (item->xformMode) {
        case 0:
            gte_SetRotMatrix(&item->mat);
        case 1:
            gte_SetTransMatrix(&item->mat);
            break;
        }
        SnoboDrawTmdObject(ctx);
        item++;
    }

    g_SnoboTmdQueueCount = 0;
    return ctx->prim;
}
