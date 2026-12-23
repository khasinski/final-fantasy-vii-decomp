//! PSYQ=3.3

#include <common.h>
#include <libgpu.h>
#include <libetc.h>

typedef struct {
    /* 0x0000 */ DRAWENV draw;
    /* 0x005C */ DISPENV disp;
    /* 0x0070 */ u32 ot[0x1000];
    /* 0x4070 */ u8 pad4070[0x294C];
} CondorDoubleBuf;

extern s16 g_CondorUploadHpFlag;
extern s16 g_CondorUploadIconId;
extern RECT g_CondorUploadRect;
extern u32 g_CondorHpBuf[];
extern s32 g_CondorVSync1;
extern s32 g_CondorVSync0;
extern s32 g_CondorFrameCount;
extern s16 g_CondorAnimTick;
extern s32 g_CondorMode;
extern s32 g_CondorSubMode;
extern CondorDoubleBuf g_CondorBuffers[2];
extern CondorDoubleBuf* g_CondorDrawBuf;
extern s32 g_CondorCurBufIdx;

void CondorUpdateAudioTick(void);
void CondorPostSwap(void);

void CondorSwapFrame(void) {
    s16 iconId;

    if (g_CondorUploadHpFlag != 0) {
        g_CondorUploadRect.x = 0x3C0;
        g_CondorUploadRect.y = 0xB0;
        g_CondorUploadRect.w = 0x40;
        g_CondorUploadHpFlag = 0;
        g_CondorUploadRect.h = 8;
        LoadImage(&g_CondorUploadRect, g_CondorHpBuf);
    }

    iconId = g_CondorUploadIconId;
    if (iconId != -1) {
        g_CondorUploadRect.x = 0x3C0;
        g_CondorUploadRect.y = 0xE0;
        g_CondorUploadRect.w = 0x40;
        g_CondorUploadRect.h = 0x10;
        if (iconId < 16) {
            LoadImage(&g_CondorUploadRect, (u32*)(0x80190040 + (iconId << 11)));
        } else {
            LoadImage(&g_CondorUploadRect, (u32*)(0x801A0040 | ((iconId & 0xF) << 11)));
        }
        g_CondorUploadIconId = -1;
    }

    g_CondorVSync1 = VSync(1);
    DrawSync(0);
    g_CondorVSync0 = VSync(0);

    PutDrawEnv((g_CondorFrameCount & 1) ? &g_CondorBuffers[0].draw : &g_CondorBuffers[1].draw);
    PutDispEnv((g_CondorFrameCount & 1) ? &g_CondorBuffers[0].disp : &g_CondorBuffers[1].disp);

    if (g_CondorMode == 2 || g_CondorSubMode == 14) {
        ClearImage((g_CondorFrameCount & 1) ? &g_CondorBuffers[0].draw.clip : &g_CondorBuffers[1].draw.clip, 0, 0, 0x30);
    }

    DrawOTag(g_CondorDrawBuf->ot + 0xFFF);
    g_CondorFrameCount++;
    g_CondorAnimTick++;
    if (g_CondorMode != 0) {
        CondorUpdateAudioTick();
    }

    if (g_CondorDrawBuf == &g_CondorBuffers[0]) {
        g_CondorDrawBuf = &g_CondorBuffers[1];
        g_CondorCurBufIdx = 1;
    } else {
        g_CondorDrawBuf = &g_CondorBuffers[0];
        g_CondorCurBufIdx = 0;
    }

    ClearOTagR(g_CondorDrawBuf->ot, 0x1000);
    CondorPostSwap();
}
