//! PSYQ=3.3

#include <common.h>
#include <libgpu.h>

typedef struct {
    /* 0x00 */ POLY_G3 poly[2];
    /* 0x38 */ u8 pad38[0x18];
} CondorPolyG3Slot;

typedef struct {
    /* 0x00 */ u8 r0, g0, b0;
    /* 0x03 */ u8 r1, g1, b1;
    /* 0x06 */ u8 r2, g2, b2;
    /* 0x09 */ u8 pad09[3];
} CondorTriColors;

typedef struct {
    /* 0x0 */ CondorPolyG3Slot* dst;
    /* 0x4 */ CondorTriColors* src;
    /* 0x8 */ s16 count;
    /* 0xA */ s16 pad0A;
} CondorColorQueueEntry;

typedef struct {
    /* 0x0000 */ TILE tiles[294];
    /* 0x1260 */ u8 pad1260[27068 - 294 * 16];
} CondorTerrainFadeBuf;

extern s32 g_CondorColorQueueCount;
extern CondorColorQueueEntry g_CondorColorQueue[];
extern s32 g_CondorBufIdx;
extern s16 g_CondorFadeMode;
extern u16 g_CondorFadePending0;
extern u16 g_CondorFadePending1;
extern u16 g_CondorFadeDoneMode;
extern CondorTerrainFadeBuf g_CondorTerrainFade[2];

void CondorUpdateFadeEffect(void);

void CondorUpdateColorQueue(void) {
    s32 i;
    s32 j;
    s32 k;
    s32 count;
    s32 isBlue;
    CondorPolyG3Slot* dst;
    CondorTriColors* src;
    POLY_G3* poly;
    u8 maxC;
    s32 c;
    TILE* tile;

    if (g_CondorColorQueueCount != 0) {
        for (i = 0; i < g_CondorColorQueueCount; i++) {
            dst = g_CondorColorQueue[i].dst;
            count = g_CondorColorQueue[i].count;
            src = g_CondorColorQueue[i].src;
            isBlue = count & 0x8000;
            count &= 0x7FFF;
            if (!isBlue) {
                for (j = 0; j < count; j++, dst++, src++) {
                    poly = &dst->poly[g_CondorBufIdx];
                    poly->r0 = src->r0;
                    poly->g0 = src->g0;
                    poly->b0 = src->b0;
                    poly->r1 = src->r1;
                    poly->g1 = src->g1;
                    poly->b1 = src->b1;
                    poly->r2 = src->r2;
                    poly->g2 = src->g2;
                    poly->b2 = src->b2;
                }
            } else {
                for (j = 0; j < count; j++) {
                    poly = &dst->poly[g_CondorBufIdx];
                    maxC = src->r0;
                    c = maxC;
                    if (c < src->g0) {
                        maxC = src->g0;
                    }
                    c = maxC;
                    if (c < src->b0) {
                        maxC = src->b0;
                    }
                    poly->b0 = maxC;
                    poly->g0 = maxC >> 1;
                    poly->r0 = maxC >> 1;

                    maxC = src->r1;
                    c = maxC;
                    if (c < src->g1) {
                        maxC = src->g1;
                    }
                    c = maxC;
                    if (c < src->b1) {
                        maxC = src->b1;
                    }
                    poly->b1 = maxC;
                    poly->g1 = maxC >> 1;
                    poly->r1 = maxC >> 1;

                    maxC = src->r2;
                    c = maxC;
                    if (c < src->g2) {
                        maxC = src->g2;
                    }
                    c = maxC;
                    if (c < src->b2) {
                        maxC = src->b2;
                    }
                    c = maxC >> 1;
                    poly->g2 = c;
                    poly->r2 = c;
                    poly->b2 = maxC;
                    dst++;
                    src++;
                }
            }
        }
        g_CondorColorQueueCount = 0;
    }

    switch (g_CondorFadeMode) {
    case 1:
        tile = g_CondorTerrainFade[g_CondorBufIdx].tiles;
        c = tile->r0;
        if (c < 128) {
            for (k = 0; k < 294; k++, tile++) {
                tile->r0 += 16;
                tile->g0 += 16;
                tile->b0 += 16;
            }
        } else {
            if (g_CondorBufIdx == 0) {
                g_CondorFadePending0 = 0;
            } else {
                g_CondorFadePending1 = 0;
            }
            if ((g_CondorFadePending0 | g_CondorFadePending1) == 0) {
                g_CondorFadeDoneMode = g_CondorFadeMode;
                g_CondorFadeMode = 0;
            }
        }
        break;

    case 2:
        CondorUpdateFadeEffect();
        break;

    case 3:
        tile = g_CondorTerrainFade[g_CondorBufIdx].tiles;
        if (tile->r0 >= 49) {
            for (k = 0; k < 294; k++, tile++) {
                tile->r0 -= 16;
                tile->g0 -= 16;
                tile->b0 -= 16;
            }
        } else {
            if (g_CondorBufIdx == 0) {
                g_CondorFadePending0 = 0;
            } else {
                g_CondorFadePending1 = 0;
            }
            if ((g_CondorFadePending0 | g_CondorFadePending1) == 0) {
                g_CondorFadeDoneMode = g_CondorFadeMode;
                g_CondorFadeMode = 0;
            }
        }
        break;
    }
}
