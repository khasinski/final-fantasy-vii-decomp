//! PSYQ=3.3 COMM=true

#include "highway_private.h"

s32 g_HighwayInputDisabled;
s32 g_HighwayPadKeys;
s32 g_HighwayPadDir;
s32 g_HighwayPadAction;
s32 g_HighwayPadReset;

void HighwayInputReset(void) {
    g_HighwayPadReset = 0;
    g_HighwayPadDir = 0;
    g_HighwayPadAction = HIGHWAY_PAD_NONE;
    g_HighwayInputDisabled = 0;
}

static inline s32 HighwayReadPad(void) {
    if (!g_HighwayInputDisabled) {
        // The minigames still pass the pad number to the no-argument reader.
        g_HighwayPadKeys = ((u32 (*)())InputReadPadsRaw)(1);
        return 0;
    }
    g_HighwayPadKeys = 0;
    return 0;
}

void HighwayInputUpdate(void) {
    // Only the size of the stack frame shows these 16 bytes. A local of HighwayReadPad would fill them too. The helper
    // with a single return gives neither the bytes nor the code.
    VECTOR unused;

    if (!HighwayReadPad()) {
        g_HighwayPadDir = 0;
        g_HighwayPadAction = HIGHWAY_PAD_NONE;
        if (g_HighwayPadKeys & PAD_LEFT) {
            g_HighwayPadDir = 4;
        }
        if (g_HighwayPadKeys & PAD_RIGHT) {
            g_HighwayPadDir = 6;
        }
        if (g_HighwayPadKeys & PAD_UP) {
            g_HighwayPadDir = 8;
            if (g_HighwayPadKeys & PAD_LEFT) {
                g_HighwayPadDir = 7;
            }
            if (g_HighwayPadKeys & PAD_RIGHT) {
                g_HighwayPadDir = 9;
            }
        }
        if (g_HighwayPadKeys & PAD_DOWN) {
            g_HighwayPadDir = 2;
            if (g_HighwayPadKeys & PAD_LEFT) {
                g_HighwayPadDir = 1;
            }
            if (g_HighwayPadKeys & PAD_RIGHT) {
                g_HighwayPadDir = 3;
            }
        }
        if (g_HighwayPadKeys & PAD_SQUARE) {
            g_HighwayPadAction = HIGHWAY_PAD_ATTACK_LEFT;
        }
        if (g_HighwayPadKeys & PAD_CIRCLE) {
            g_HighwayPadAction = HIGHWAY_PAD_ATTACK_RIGHT;
        }
    }
}
