#ifndef GUIDE_FRAME_H
#define GUIDE_FRAME_H

#include "guide.h"
#include <libgs.h>

// PsyQ addresses these common symbols relative to gp in each frame module.
s32 g_FrameDebug;
u16 g_PreviousButtons1, g_PreviousButtons2;
u16 g_Pad1, g_Pad2;
u16 g_Input1, g_Input2;
s32 g_Repeat1, g_Delay1, g_Interval1, g_Held1;
s32 g_Repeat2, g_Delay2, g_Interval2, g_Held2;
s32 g_RepeatMask1, g_RepeatMask2;
u32 g_Mouse1, g_Mouse2;
u32 g_PreviousMouse1, g_PreviousMouse2;
u32 g_MouseInput1, g_MouseInput2;

s32 g_Buffer;
s32 g_Width;
s32 g_Height;
s32 g_DepthBits;
GsOT_TAG* g_TagPool;
s32 g_TicksA;
s32 g_TicksB;
s32 g_CountdownA;
s32 g_CountdownB;

s32 g_ShowStats;
s32 g_MaxPacketBytes;
s32 g_PacketCapacity;
u8* g_Packets;
s16 g_Sync;
s16 g_DebugX;
s16 g_DebugY;

typedef struct {
    u8 status;
    u8 id;
    u8 buttonsHi;
    u8 buttonsLo;
    u8 dx;
    u8 dy;
    // Each port reserves 32 bytes, even for a four-byte digital pad report.
    u8 payload[26];
} GuidePadPacket;

extern GuidePadPacket g_PadPackets[2];

void GuideBindPads(GuidePadPacket* first, s32 size1, GuidePadPacket* second, s32 size2);
void GuideStartPads(void);

void GuideBeginFrame(void);
void GuidePollInput(void);
void GuideSwapBuffers(void);
s32 GuideReadClock(void);
void GuideResetClock(void);
void GuideSetOffsets(u16 x0, u16 y0, u16 x1, u16 y1);
u8* GuidePacketCursor(void);

void GuideInitClock(void);
typedef struct {
    s32 x, y, z;
    u8 r, g, b, pad;
} GuideLight;

void GuideSetLight(s32 index, GuideLight* light);
void GuideSetLightMode(s32 mode);
void GuideInitLights(s32 mode, s32 intensity);
void GuideSetFarClip(s32 distance);
void GuideSetNearClip(s32 distance);
s32 ResetRCnt(u32 counter);

#endif
