//! PSYQ=4.0 G=8 COMM=true O=1 CC1=2.6.3
#include "frame.h"
#include <libetc.h>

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
extern GsOT g_OrderingTables[2];

void GuideBeginFrame(void) {
    GsSetWorkBase(g_Packets + g_Buffer * g_PacketCapacity);
    GsClearOt(0, 0, &g_OrderingTables[g_Buffer]);
}

u16 GuideReadPad(s32 port) {
    u16 value;

    if (g_PadPackets[port].status == 0 && g_PadPackets[port].id >> 4 == 4) {
        value = (~g_PadPackets[port].buttonsLo & 0xFF) | ((u32)~g_PadPackets[port].buttonsHi << 8);
    } else {
        value = 0;
    }
    return value;
}

u32 GuideReadMouse(s32 port) {
    u32 value;

    if (g_PadPackets[port].status == 0 && g_PadPackets[port].id >> 4 == 1) {
        value = (~g_PadPackets[port].buttonsLo & (MOUSEleft | MOUSEright)) | (g_PadPackets[port].dx << 16) |
                ((u32)g_PadPackets[port].dy << 24);
    } else {
        value = 0;
    }
    return value;
}

#define READ_PADS() { \
    g_PreviousButtons1 = g_Pad1; \
    g_PreviousButtons2 = g_Pad2; \
    g_Pad1 = GuideReadPad(0); \
    g_Pad2 = GuideReadPad(1); \
}

// At the first repeat the counter advances from 0xFFFF to 0x10000.
// Holding the same buttons now uses the repeat interval instead of the initial delay.
#define REPEAT_PAD(port) { \
    g_Input##port = (g_PreviousButtons##port ^ g_Pad##port) & g_Pad##port; \
    if (g_Repeat##port) { \
        if (g_Held##port == g_Delay##port || g_Held##port == g_Interval##port + 0x10000) { \
            g_Input##port |= g_Pad##port & g_RepeatMask##port; \
            g_Held##port = 0xFFFF; \
        } \
        if (g_Pad##port != g_PreviousButtons##port) { \
            g_Held##port = 0; \
        } else { \
            g_Held##port++; \
        } \
    } \
}

void GuidePollInput(void) {
    // In debug mode Select on port 2 waits for a new Start press or a Select release.
    if (g_FrameDebug) {
        do {
            READ_PADS();
        } while ((g_Pad2 & PADselect) && (!(g_Pad2 & PADstart) || (g_PreviousButtons2 & PADstart)));
    } else {
        READ_PADS();
    }

    REPEAT_PAD(1);
    REPEAT_PAD(2);
    g_PreviousMouse1 = g_Mouse1;
    g_Mouse1 = GuideReadMouse(0);
    g_PreviousMouse2 = g_Mouse2;
    g_Mouse2 = GuideReadMouse(1);
    g_MouseInput1 = (g_PreviousMouse1 ^ g_Mouse1) & g_Mouse1;
    g_MouseInput2 = (g_PreviousMouse2 ^ g_Mouse2) & g_Mouse2;
}
