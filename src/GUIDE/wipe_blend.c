//! PSYQ=4.0 G=8 COMM=true O=1 CC1=2.6.3
#include "wipe.h"

// The old page gets darker while the new one, added to it, gets brighter.

void GuideStartBlend(s32 frames) {
    GuideSprite* sprite;

    GuideInitWipe2D();
    if (g_WipeState == WIPE_NONE) {
        return;
    }
    sprite = g_Wipe2D;
    sprite->attribute |= 0x50000000;
    sprite++;
    sprite->attribute |= 0x50000000;
    g_WipeTime = 0;
    g_WipeLength = frames > 0 ? frames : 32;
}

void GuideUpdateBlend(void) {
    GuideSprite *old, *new;
    s16 level;

    if (g_WipeState == WIPE_NONE) {
        return;
    }
    old = g_Wipe2D;
    new = &old[2];
    g_WipeTime++;
    level = g_WipeTime * 128 / g_WipeLength;
    old->r = old->g = old->b = 128 - level < 0 ? 0 : 128 - level;
    old++;
    new->r = new->g = new->b = level > 128 ? 128 : level;
    new++;
    old->r = old->g = old->b = 128 - level < 0 ? 0 : 128 - level;
    new->r = new->g = new->b = level > 128 ? 128 : level;
}

void GuideDrawBlend(void) {
    GuideDrawWipe2D(1, 1);
    GuideDrawWipe2D(0, 0);
}

s32 GuideBlendRunning(void) {
    if (g_WipeTime <= g_WipeLength && g_WipeState != WIPE_NONE) {
        return 1;
    }
    GuideFreeWipes();
    return 0;
}
