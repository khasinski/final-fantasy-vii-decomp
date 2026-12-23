//! PSYQ=3.3

#include <common.h>
#include <libgpu.h>
#include <libetc.h>

typedef struct {
    /* 0x0000 */ u8 pad0000[0x5330];
    /* 0x5330 */ SPRT_16 mapTiles[294];
} CondorDb;

typedef struct {
    s16 cmd;
    s16 pad02;
    s32 arg1;
    s32 arg2;
} AkaoCmd;

extern u32 g_CondorPadTrg;
extern s16 g_CondorPauseFlag;
extern AkaoCmd g_AkaoCmd;
extern RECT g_CondorRect;
extern u16 g_CondorSavedCamX;
extern u16 g_CondorSavedCamY;
extern u16 g_CondorCamX;
extern u16 g_CondorCamY;
extern CondorDb* g_CondorDb;
extern s32 g_CondorMode;

void AkaoExec(void);
void CondorRenderFrame(void);
void CondorSwapBuffers(void);

static inline void CondorResetMapTiles(void) {
    CondorDb* db;
    SPRT_16* sprt;
    u16 clut;
    s32 y;
    s32 x;

    db = g_CondorDb;
    clut = GetClut(0, 0x1F0);
    sprt = db->mapTiles;
    for (y = 0; y < 14; y++) {
        for (x = 0; x < 21; x++) {
            sprt->clut = clut;
            sprt->b0 = 0x80;
            sprt->g0 = 0x80;
            sprt->r0 = 0x80;
            sprt++;
        }
    }
}

s32 CondorHandlePauseRedraw(void) {
    g_CondorPauseFlag = 1;
    if (g_CondorPadTrg & 0x100) {
        g_AkaoCmd.cmd = 0x2B;
        g_AkaoCmd.arg1 = 0x40;
        g_AkaoCmd.arg2 = 1;
        AkaoExec();
        DrawSync(0);
        VSync(0);
        SetDispMask(0);

        g_CondorRect.x = 0x140;
        g_CondorRect.y = 0;
        g_CondorRect.w = 0xA0;
        g_CondorRect.h = 0xDC;
        g_CondorCamX = g_CondorSavedCamX;
        g_CondorCamY = g_CondorSavedCamY;
        LoadImage(&g_CondorRect, (u32*)0x80150220);
        DrawSync(0);

        g_CondorRect.x = 0;
        g_CondorRect.y = 0x1F0;
        g_CondorRect.w = 0x100;
        g_CondorRect.h = 1;
        LoadImage(&g_CondorRect, (u32*)0x80150014);
        DrawSync(0);

        g_CondorMode = 0;
        CondorResetMapTiles();
        CondorRenderFrame();
        CondorSwapBuffers();

        CondorResetMapTiles();
        CondorRenderFrame();
        CondorSwapBuffers();

        CondorResetMapTiles();
        CondorRenderFrame();
        CondorSwapBuffers();

        VSync(0);
        SetDispMask(1);
        g_CondorPauseFlag = 0;
    }
}
