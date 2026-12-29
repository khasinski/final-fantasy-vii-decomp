//! PSYQ=3.5 G=8 COMM=true
#include "frame.h"

s32 g_PadSignature;

void GuideInitPad(void) {
    g_PadSignature = 0x6227;
    printf("PSZ Library Ver 3.00 Copyright (C) 1995,1996 R.Matsumoto & GTV\n");
    GuideBindPads(&g_PadPackets[0], sizeof(GuidePadPacket), &g_PadPackets[1], sizeof(GuidePadPacket));
    GuideStartPads();
}

s32 GuideWaitForPadInit(void) {
    while (g_PadSignature != 0x6227) {
    }
    return 0;
}
