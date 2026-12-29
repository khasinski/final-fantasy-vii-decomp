//! PSYQ=4.0 G=8 COMM=true O=1 CC1=2.6.3
#include "wipe.h"

// A fade through a colour.

extern GuideBorder g_FadeBox;
extern s16 g_WipeRed, g_WipeGreen, g_WipeBlue;

void GuideStartFade(s32 frames, s32 r, s32 g, s32 b) {
    GuideInitWipe2D();
    if (g_WipeState == WIPE_NONE) {
        return;
    }
    g_WipeRed = r & 0xFF;
    g_WipeGreen = g & 0xFF;
    g_WipeBlue = b & 0xFF;
    g_WipeTime = 0;
    g_WipeOpenTime = -1;
    g_WipeLength = frames > 0 ? frames / 2 : 32;
    g_FadeBox.attribute = 0x50000000;
    g_FadeBox.x = -256;
    g_FadeBox.y = -120;
    g_FadeBox.width = 512;
    g_FadeBox.height = 240;
}

void GuideUpdateFade(void) {
    GuideSprite* sprite;

    if (g_WipeState == WIPE_NONE) {
        return;
    }
    if (g_WipeOpenTime < 0) {
        g_WipeTime++;
        sprite = g_Wipe2D;
        sprite->r = sprite->g = sprite->b = 128 - g_WipeTime * 128 / g_WipeLength;
        sprite++;
        sprite->r = sprite->g = sprite->b = sprite[-1].r;
        g_FadeBox.r = g_WipeRed * g_WipeTime / g_WipeLength;
        g_FadeBox.g = g_WipeGreen * g_WipeTime / g_WipeLength;
        g_FadeBox.b = g_WipeBlue * g_WipeTime / g_WipeLength;
        if (g_WipeTime == g_WipeLength) {
            g_WipeOpenTime = 0;
        }
    } else {
        sprite = &g_Wipe2D[2];
        sprite->r = sprite->g = sprite->b =
            g_WipeOpenTime * 128 / g_WipeLength > 128 ? 128 : g_WipeOpenTime * 128 / g_WipeLength;
        sprite++;
        sprite->r = sprite->g = sprite->b = sprite[-1].r;
        g_FadeBox.r = g_WipeRed * (g_WipeLength - g_WipeOpenTime) / g_WipeLength;
        g_FadeBox.g = g_WipeGreen * (g_WipeLength - g_WipeOpenTime) / g_WipeLength;
        g_FadeBox.b = g_WipeBlue * (g_WipeLength - g_WipeOpenTime) / g_WipeLength;
        g_WipeOpenTime++;
    }
}

void GuideDrawFade(void) {
    GuideDrawBorder(&g_FadeBox, &g_OrderingTables[g_Buffer], 0);
    if (g_WipeOpenTime <= 0) {
        GuideDrawWipe2D(0, 1);
    } else {
        GuideDrawWipe2D(1, 1);
    }
}

s32 GuideFadeRunning(void) {
    if (g_WipeOpenTime > g_WipeLength + 1 || g_WipeState == WIPE_NONE) {
        GuideFreeWipes();
        return 0;
    }
    return 1;
}
