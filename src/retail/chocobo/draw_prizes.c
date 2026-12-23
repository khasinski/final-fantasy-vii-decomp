//! PSYQ=4.0 CC1=2.7.2 UNROLL=true FORCE_ADDR=true

#include <common.h>
#include <libgte.h>
#include <libgpu.h>

#if defined(RETAIL_JP_INT)
#define CHOCOBO_PRIZE_STRIDE 16
#define CHOCOBO_PRIZE_NAME_LEN 9
#elif defined(RETAIL_USA) || defined(RETAIL_PAL)
#define CHOCOBO_PRIZE_STRIDE 16
#define CHOCOBO_PRIZE_NAME_LEN 16
#elif defined(RETAIL_PAL_FR)
#define CHOCOBO_PRIZE_STRIDE 18
#define CHOCOBO_PRIZE_NAME_LEN 18
#else
#define CHOCOBO_PRIZE_STRIDE 17
#define CHOCOBO_PRIZE_NAME_LEN 17
#endif

typedef struct {
    /* 0x00000 */ u_long ot[0x1000];
    /* 0x04000 */ u8 unk4000[0x10];
    /* 0x04010 */ POLY_FT4 prims[2500];
} ChocoboDrawBuffer;

extern u8 g_ChocoboPrizeNames[][CHOCOBO_PRIZE_STRIDE];
extern s32 g_ChocoboPrizeIndices[3];
extern ChocoboDrawBuffer* g_ChocoboCurBuf;
extern s32 g_ChocoboPrimCount;

void ChocoboDrawText(const u8* str, s32 len, s32 x, s32 y);

void ChocoboDrawPrizes(void) {
    s32 i;

    ChocoboDrawText(g_ChocoboPrizeNames[g_ChocoboPrizeIndices[0]], CHOCOBO_PRIZE_NAME_LEN, 0x25, 0xAC);
    ChocoboDrawText(g_ChocoboPrizeNames[g_ChocoboPrizeIndices[1]], CHOCOBO_PRIZE_NAME_LEN, 0x25, 0xC0);
    ChocoboDrawText(g_ChocoboPrizeNames[g_ChocoboPrizeIndices[2]], CHOCOBO_PRIZE_NAME_LEN, 0x25, 0xD4);
    for (i = 0; i < 3; i++) {
        g_ChocoboCurBuf->prims[g_ChocoboPrimCount].x0 = g_ChocoboCurBuf->prims[g_ChocoboPrimCount].x2 = 15;
        g_ChocoboCurBuf->prims[g_ChocoboPrimCount].y0 = g_ChocoboCurBuf->prims[g_ChocoboPrimCount].y1 = i * 21 + 0xA9;
        g_ChocoboCurBuf->prims[g_ChocoboPrimCount].x1 = g_ChocoboCurBuf->prims[g_ChocoboPrimCount].x3 = 15 + 16;
        g_ChocoboCurBuf->prims[g_ChocoboPrimCount].y2 = g_ChocoboCurBuf->prims[g_ChocoboPrimCount].y3 = i * 21 + 0xA9 + 16;
        g_ChocoboCurBuf->prims[g_ChocoboPrimCount].tpage = GetTPage(0, 0, 640, 256);
        g_ChocoboCurBuf->prims[g_ChocoboPrimCount].clut = 0x7A64;
        g_ChocoboCurBuf->prims[g_ChocoboPrimCount].u0 = g_ChocoboCurBuf->prims[g_ChocoboPrimCount].u2 = 0xD8;
        g_ChocoboCurBuf->prims[g_ChocoboPrimCount].u1 = g_ChocoboCurBuf->prims[g_ChocoboPrimCount].u3 = 0xD8 + 16;
        g_ChocoboCurBuf->prims[g_ChocoboPrimCount].v0 = g_ChocoboCurBuf->prims[g_ChocoboPrimCount].v1 = i * 34 + 0x98;
        g_ChocoboCurBuf->prims[g_ChocoboPrimCount].v2 = g_ChocoboCurBuf->prims[g_ChocoboPrimCount].v3 = i * 34 + 0x98 + 16;
        *(u32*)&g_ChocoboCurBuf->prims[g_ChocoboPrimCount].r0 = 0x2E808080;
        setlen(&g_ChocoboCurBuf->prims[g_ChocoboPrimCount], 9);
        addPrim(&g_ChocoboCurBuf->ot[2], &g_ChocoboCurBuf->prims[g_ChocoboPrimCount]);
        g_ChocoboPrimCount++;
    }
}
