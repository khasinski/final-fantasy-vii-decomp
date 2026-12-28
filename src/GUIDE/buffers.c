//! PSYQ=4.0 G=8 COMM=true
#include "frame.h"

extern DISPENV g_ActiveDisplay;
extern s16 g_ActiveBuffer;
extern u32 g_FrameNumber;
extern s16 g_DisplayX[2], g_DisplayY[2];
extern s16 g_DrawX[2], g_DrawY[2];
extern s16 g_ProjectionOffset;
extern s32 g_FarClip;
extern u8* g_PacketCursor;

void GuideSwapBuffers(void) {
    g_ActiveDisplay.disp.x = g_DisplayX[g_ActiveBuffer];
    g_ActiveDisplay.disp.y = g_DisplayY[g_ActiveBuffer];
    PutDispEnv(&g_ActiveDisplay);
    SetDispMask(1);
    g_FrameNumber++;
    g_FrameNumber = g_FrameNumber ? g_FrameNumber : 1;
    g_ActiveBuffer = !g_ActiveBuffer;
    GsSetDrawBuffClip();
    GsSetDrawBuffOffset();
}

void GuideSetFarClip(s32 distance) { g_FarClip = distance; }

void GuideSetOffsets(u16 x0, u16 y0, u16 x1, u16 y1) {
    g_DisplayX[0] = x0;
    g_DisplayX[1] = x1;
    g_DisplayY[0] = y0;
    g_DisplayY[1] = y1;
    if (g_ProjectionOffset) {
        g_DrawX[0] = 0;
        g_DrawX[1] = 0;
        g_DrawY[0] = 0;
        g_DrawY[1] = 0;
    } else {
        g_DrawX[0] = x0;
        g_DrawX[1] = x1;
        g_DrawY[0] = y0;
        g_DrawY[1] = y1;
    }
    GsSetDrawBuffClip();
    GsSetDrawBuffOffset();
}

void GsClearOt(u_short offset, u_short point, GsOT* ot) {
    ot->offset = offset;
    ot->point = point;
    ot->tag = ot->org + (1 << ot->length) - 1;
    ClearOTagR((OT_TYPE*)ot->org, 1 << ot->length);
}

void GsSetWorkBase(PACKET* ptr) { g_PacketCursor = ptr; }

u8* GuidePacketCursor(void) { return g_PacketCursor; }
