//! PSYQ=3.3

#include <common.h>

typedef struct {
    /* 0x00 */ u32 tag;
    /* 0x04 */ u8 r0;
    /* 0x05 */ u8 g0;
    /* 0x06 */ u8 b0;
    /* 0x07 */ u8 code;
    /* 0x08 */ u8 pad08[0x08];
} CondorFadePoly;

typedef struct {
    /* 0x0000 */ CondorFadePoly polys[294];
    /* 0x1260 */ u8 pad1260[0x575C];
} CondorStageBuf;

extern s32 g_CondorBufIdx;
extern CondorStageBuf g_CondorStageBufs[];
extern s16 g_CondorPhase;
extern s16 g_CondorNextPhase;
extern s16 g_CondorBufDirty0;
extern s16 g_CondorBufDirty1;

void CondorInitStagePhase(void) {
    if (g_CondorStageBufs[g_CondorBufIdx].polys[0].r0 < 81) {
        g_CondorPhase = 3;
    } else {
        g_CondorPhase = 1;
    }
    g_CondorNextPhase = 2;
    g_CondorBufDirty1 = 1;
    g_CondorBufDirty0 = 1;
}

void CondorUpdateStageFade(void) {
    CondorFadePoly* poly;
    s32 i;

    poly = g_CondorStageBufs[g_CondorBufIdx].polys;
    if (g_CondorPhase == 1) {
        if (poly->r0 >= 81) {
            for (i = 0; i < 294; i++) {
                poly->r0 += 240;
                poly->g0 += 240;
                poly->b0 += 240;
                poly++;
            }
        } else {
            if (g_CondorBufIdx == 0) {
                g_CondorBufDirty0 = 0;
            } else {
                g_CondorBufDirty1 = 0;
            }
            if ((g_CondorBufDirty0 | g_CondorBufDirty1) == 0) {
                g_CondorPhase = g_CondorNextPhase;
                g_CondorNextPhase = 0;
            }
        }
    }
    if (g_CondorPhase == 3) {
        if (poly->r0 < 80) {
            for (i = 0; i < 294; i++, poly++) {
                poly->r0 += 16;
                poly->g0 += 16;
                poly->b0 += 16;
            }
        } else {
            if (g_CondorBufIdx == 0) {
                g_CondorBufDirty0 = 0;
            } else {
                g_CondorBufDirty1 = 0;
            }
            if ((g_CondorBufDirty0 | g_CondorBufDirty1) == 0) {
                g_CondorPhase = g_CondorNextPhase;
                g_CondorNextPhase = 0;
            }
        }
    }
    if (g_CondorPhase == 2) {
        if (g_CondorBufIdx == 0) {
            g_CondorBufDirty0 = 0;
        } else {
            g_CondorBufDirty1 = 0;
        }
        if ((g_CondorBufDirty0 | g_CondorBufDirty1) == 0) {
            g_CondorPhase = g_CondorNextPhase;
            g_CondorNextPhase = 0;
        }
    }
}
