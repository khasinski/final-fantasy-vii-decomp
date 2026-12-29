//! PSYQ=4.0
#include "display.h"
#include "guide.h"
#include <libetc.h>

enum { GPU_BLOCK_FILL = 2 };

void GuideInitGraphics(u16 width, u16 height, u16 mode, u16 dither, u16 rgb24) {
    GuideInitDisplay(width, height, mode, dither, rgb24);
    GuideInitGeometry();
    g_ActiveBuffer = 0;
    GuideResetDisplayState(width, height);
    GsSetDrawBuffClip();
    GsSetDrawBuffOffset();
}

void GuideInitDisplay(u16 width, u16 height, u16 mode, u16 dither, u16 rgb24) {
    ResetGraph(((mode >> 4) & 3) == 3 ? 3 : 0);
    g_DrawEnvironment.ofs[0] = g_DrawEnvironment.ofs[1] = 0;
    g_DrawEnvironment.tw.x = g_DrawEnvironment.tw.y = g_DrawEnvironment.tw.w = g_DrawEnvironment.tw.h = 0;
    g_DrawEnvironment.tpage = 0;
    g_DrawEnvironment.dtd = dither;
    g_DrawEnvironment.dfe = 0;
    g_DrawEnvironment.isbg = 0;
    PutDrawEnv(&g_DrawEnvironment);
    g_ActiveDisplay.disp.x = 0;
    g_ActiveDisplay.disp.y = 0;
    g_ActiveDisplay.disp.w = width;
    g_ActiveDisplay.disp.h = height;
    g_ActiveDisplay.screen.x = 0;
    g_ActiveDisplay.screen.y = 0;
    g_ActiveDisplay.screen.w = 0;
    g_ActiveDisplay.screen.h = 0;
    if (GetVideoMode() == MODE_PAL) {
        g_ActiveDisplay.screen.y = 24;
        g_ActiveDisplay.pad0 = 1;
    }
    g_ActiveDisplay.isinter = mode & DISPLAY_INTERLACE;
    g_ProjectionOffset = mode & DISPLAY_GPU_OFFSET;
    g_ActiveDisplay.isrgb24 = rgb24;
    PutDispEnv(&g_ActiveDisplay);
}

// Changes the size and the mode without a reset of the GPU.
void GsInitGraph2(u16 width, u16 height, u16 mode, u16 dither, u16 rgb24) {
    g_ActiveDisplay.disp.w = width;
    g_ActiveDisplay.disp.h = height;
    g_DrawEnvironment.tpage = 0;
    g_DrawEnvironment.dtd = dither;
    g_DrawEnvironment.dfe = 0;
    g_DrawEnvironment.isbg = 0;
    g_ActiveDisplay.isinter = mode & DISPLAY_INTERLACE;
    g_ProjectionOffset = mode & DISPLAY_GPU_OFFSET;
    g_ActiveDisplay.isrgb24 = rgb24;
    GuideResetDisplayState(width, height);
}

void GuideResetDisplayState(u16 width, u16 height) {
    s32 ratio;
    s32 w, h;

    g_ScreenHeight = height;
    g_ScreenWidth = width;
    g_IdentityMatrix.m[0][1] = g_IdentityMatrix.m[0][2] = 0;
    g_IdentityMatrix.m[1][0] = g_IdentityMatrix.m[1][2] = 0;
    g_IdentityMatrix.m[2][0] = g_IdentityMatrix.m[2][1] = 0;
    g_IdentityMatrix.t[0] = g_IdentityMatrix.t[1] = g_IdentityMatrix.t[2] = 0;
    g_IdentityMatrix.m[2][2] = g_IdentityMatrix.m[1][1] = g_IdentityMatrix.m[0][0] = 4096;
    g_ScreenMatrix = g_IdentityMatrix;
    w = g_ScreenWidth;
    h = g_ScreenHeight;
    ratio = h * 0x4000 / w;
    g_LightMatrix = g_IdentityMatrix;
    g_ScreenMatrix.m[1][1] = ratio / 3;
    g_LightMatrix.m[0][0] = g_LightMatrix.m[1][1] = g_LightMatrix.m[2][2] = 0;
    g_LightColorMatrix = g_LightMatrix;
    g_DrawX[0] = 0;
    g_DrawX[1] = 0;
    g_DrawY[0] = 0;
    g_DrawY[1] = 0;
    g_ScreenCenter.x = g_ScreenCenter.y = 0;
    g_ClipArea.x = g_ClipArea.y = 0;
    g_ClipArea.w = w;
    g_ClipArea.h = h;
    setlen(&g_ClearPackets[0], 3);
    setcode(&g_ClearPackets[0], GPU_BLOCK_FILL);
    setlen(&g_ClearPackets[1], 3);
    setcode(&g_ClearPackets[1], GPU_BLOCK_FILL);
    g_FrameNumber = 1;
}

void GsSortClear(u8 r, u8 g, u8 b, GsOT* table) {
    g_ClearPackets[g_ActiveBuffer].r0 = r;
    g_ClearPackets[g_ActiveBuffer].g0 = g;
    g_ClearPackets[g_ActiveBuffer].b0 = b;
    g_ClearPackets[g_ActiveBuffer].x0 = g_DisplayX[g_ActiveBuffer];
    g_ClearPackets[g_ActiveBuffer].y0 = g_DisplayY[g_ActiveBuffer];
    g_ClearPackets[g_ActiveBuffer].h = g_ScreenHeight;
    if (g_ActiveDisplay.isrgb24) {
        // Three bytes per pixel, and the width counts halfwords.
        g_ClearPackets[g_ActiveBuffer].w = g_ScreenWidth * 3 / 2;
    } else {
        g_ClearPackets[g_ActiveBuffer].w = g_ScreenWidth;
    }
    AddPrim(table->tag, &g_ClearPackets[g_ActiveBuffer]);
}

int GsGetActiveBuff(void) { return g_ActiveBuffer; }

void GsSetDrawBuffOffset(void) {
    s32 x, y;

    if (g_ProjectionOffset) {
        g_DrawEnvironment.ofs[0] = g_ScreenCenter.x + g_DisplayX[g_ActiveBuffer];
        g_DrawOffset.x = g_DrawOffset.y = 0;
        g_DrawEnvironment.ofs[1] = g_ScreenCenter.y + g_DisplayY[g_ActiveBuffer];
        PutDrawEnv(&g_DrawEnvironment);
    } else {
        x = g_ScreenCenter.x + g_DisplayX[g_ActiveBuffer ? 0 : 1];
        y = g_ScreenCenter.y + g_DisplayY[g_ActiveBuffer ? 0 : 1];
        SetGeomOffset(x, y);
        g_DrawOffset.x = x;
        g_DrawOffset.y = y;
    }
}

void GsSetDrawBuffClip(void) {
    s32 x = g_ClipArea.x + g_DisplayX[g_ActiveBuffer];
    s32 y = g_ClipArea.y + g_DisplayY[g_ActiveBuffer];

    g_DrawEnvironment.clip.x = x;
    g_DrawEnvironment.clip.y = y;
    g_DrawEnvironment.clip.w = g_ClipArea.w;
    g_DrawEnvironment.clip.h = g_ClipArea.h;
    PutDrawEnv(&g_DrawEnvironment);
}
