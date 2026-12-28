//! PSYQ=4.0 G=8 COMM=true O=1 CC1=2.6.3
#include "frame.h"
#include <kernel.h>
#include <libapi.h>

extern DISPENV g_ActiveDisplay;

void GuideEnableRepeat(s32 port, s32 delay, s32 interval, s32 mask) {
    if (port == 0) {
        g_Repeat1 = 1;
        g_Delay1 = delay;
        g_Interval1 = interval;
        g_RepeatMask1 = mask;
    }
    if (port == 1) {
        g_Repeat2 = 1;
        g_Delay2 = delay;
        g_Interval2 = interval;
        g_RepeatMask2 = mask;
    }
}

void GuideDisableRepeat(s32 port) {
    if (port == 0) {
        g_Repeat1 = 0;
    }
    if (port == 1) {
        g_Repeat2 = 0;
    }
}

void GuideInitRenderer(s32 depthBits, s32 packetCapacity, u8* buffer, s32 debug) {
    RECT area = {0, 0, 640, 480};

    GuideInitClock();
    DrawSync(0);
    ClearImage(&area, 0, 0, 0);
    DrawSync(0);
    SetDispMask(1);
    g_DepthBits = depthBits;
    g_PacketCapacity = packetCapacity;
    // Two ordering tables of four-byte tags precede the two packet buffers.
    g_TagPool = (GsOT_TAG*)buffer;
    g_Packets = buffer + (8 << depthBits);
    g_DebugX = 0;
    g_DebugY = 0;
    g_MaxPacketBytes = 0;
    g_View.eyeX = 0;
    g_View.eyeY = 0;
    g_View.eyeZ = 0;
    g_View.targetX = 0;
    g_View.targetY = 0;
    g_View.targetZ = 1024;
    g_View.roll = 0;
    g_View.parent = NULL;
    GuideSetView(&g_View);
    GuideSetProjection(500);
    GuideSetNearClip(0);
    GuideSetFarClip(3600);
    GuideInitLights(0, 150);
    GuideSetLightMode(0);
    g_Input1 = g_Input2 = 0;
    g_PreviousButtons1 = g_PreviousButtons2 = 0;
    g_Pad1 = g_Pad2 = 0;
    g_Repeat1 = g_Repeat2 = 0;
    g_MouseInput1 = g_MouseInput2 = 0;
    g_PreviousMouse1 = g_PreviousMouse2 = 0;
    g_Mouse1 = g_Mouse2 = 0;
    g_Width = g_ActiveDisplay.disp.w;
    g_FrameDebug = debug;
    g_ShowStats = 1;
    if (debug) {
        GuideOpenDebugFont();
    }
}

void GuideInitClock(void) {
    SetRCnt(RCntCNT1, 0xFFFF, 0x2000);
    StartRCnt(RCntCNT1);
}

s32 GuideReadClock(void) { return GetRCnt(RCntCNT1); }

void GuideResetClock(void) { ResetRCnt(RCntCNT1); }
