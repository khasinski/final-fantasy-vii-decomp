//! PSYQ=3.3 COMM=true
// Provenance: written here from the disassembly, see docs/sdk-sources.md.
// Stops the drawing of an ordering table, lets another one go first and takes the first one up again.

#include <common.h>
#include <libgte.h>
#include <libgpu.h>

#define DMA_ENABLE 0x01000000
#define DMA_SYNC_CHOPPING 0x700 // D_CHCR bits 8-10: chopping enable (bit 8) and sync mode (bits 9-10)
#define DMA_CHAIN 0x01000401
#define END_OF_LIST 0xFFFFFF
#define GPU_IDLE 0x04000000
#define GPU_GET_INFO 0x10000000
#define GPU_DMA_TO_GPU 0x04000002

static volatile u_long* dma_madr = (u_long*)0x1F8010A0;
static volatile u_long* dma_bcr = (u_long*)0x1F8010A4;
static volatile u_long* dma_chcr = (u_long*)0x1F8010A8;
static volatile u_long* gpu_data = (u_long*)0x1F801810;
static volatile u_long* gpu_status = (u_long*)0x1F801814;

typedef struct {
    u_long tag;
    u_long code[5];
} DR_CONT;

DR_CONT _CntDrEnv; // puts the drawing environment back in front of the rest of the table

// The rest of the table that was being drawn, 0 if there is none and -1 if the DMA was not going through a table.
u_long* BreakDraw(void) {
    u_long* volatile rest;

    if (!(*dma_chcr & DMA_ENABLE)) {
        return 0;
    }
    if ((*dma_chcr & DMA_SYNC_CHOPPING) >> 8 != 4) {
        return (u_long*)-1;
    }
    *dma_chcr &= ~DMA_ENABLE;
    rest = (u_long*)*dma_chcr;
    rest = (u_long*)*dma_madr;
    if (((u_long)rest & END_OF_LIST) != END_OF_LIST) {
        return rest;
    }
    return 0;
}

// Waits until the GPU is idle: 0, or -1 after maxCount tries.
int IsIdleGPU(int maxCount) {
    int i = 0;

    while (!(*gpu_status & GPU_IDLE)) {
        if (maxCount < i++) {
            return -1;
        }
    }
    return 0;
}

#define LAST_PRIM(p, table)                                                                                            \
    for (p = table; !isendprim(nextPrim(p)); p = nextPrim(p)) {                                                        \
    }

// Links the list `rest` behind the last primitive of the table and starts to draw the table.
#define DRAW_AND_CONTINUE(table, rest)                                                                                 \
    LAST_PRIM(last, table)                                                                                             \
    if (rest) {                                                                                                        \
        setaddr(&_CntDrEnv, rest);                                                                                     \
    } else {                                                                                                           \
        setaddr(&_CntDrEnv, getaddr(last));                                                                            \
    }                                                                                                                  \
    setaddr(last, &_CntDrEnv);                                                                                         \
    *gpu_status = GPU_DMA_TO_GPU;                                                                                      \
    *dma_madr = (u_long)table;                                                                                         \
    *dma_bcr = 0;                                                                                                      \
    *dma_chcr = DMA_CHAIN;

// Draws a table and then goes on with the one that BreakDraw stopped.
void ContinueDraw(u_long* insaddr, u_long* contaddr) {
    u_long* last;

    setlen(&_CntDrEnv, 5);
    *gpu_status = GPU_GET_INFO | 2;
    _CntDrEnv.code[0] = (*gpu_data & 0xFFFFF) | 0xE2000000;
    *gpu_status = GPU_GET_INFO | 3;
    _CntDrEnv.code[1] = (*gpu_data & 0xFFFFF) | 0xE3000000;
    *gpu_status = GPU_GET_INFO | 4;
    _CntDrEnv.code[2] = (*gpu_data & 0xFFFFF) | 0xE4000000;
    *gpu_status = GPU_GET_INFO | 5;
    _CntDrEnv.code[3] = (*gpu_data & 0x7FFFFF) | 0xE5000000;
    _CntDrEnv.code[4] = (*gpu_status & 0x7FF) | 0xE1000000;
    DRAW_AND_CONTINUE(insaddr, contaddr)
}

// The same, but only the texture page is put back.
void ContinueDraw_3_6(u_long* insaddr, u_long* contaddr) {
    u_long* last;

    setlen(&_CntDrEnv, 2);
    _CntDrEnv.code[0] = (*gpu_status & 0x7FF) | 0xE1000000;
    _CntDrEnv.code[1] = 0;
    DRAW_AND_CONTINUE(insaddr, contaddr)
}
