//! PSYQ=3.5 O=1 G=8 COMM=true
#include "wipe.h"

// One page grows or shrinks between a rectangle and the whole screen, over the other page.

s16 g_ZoomStrips;

extern s16 g_WipeKind;

void GuideStartGrow(s32 frames, s32 page) {
    GuideSprite* sprite;
    s16 i, x;

    if (page) {
        g_WipeKind = 1;
    } else {
        g_WipeKind = 0;
    }
    GuideInitWipe2D();
    if (g_WipeState == WIPE_NONE) {
        return;
    }
    sprite = &g_Wipe2D[g_WipeKind * 2];
    x = g_ZoomRect.x;
    for (i = 0; i < 2; i++) {
        sprite->tpage = g_WipeKind * 16 + 8 + x / 64;
        sprite->width = g_ZoomRect.w / 2;
        sprite->height = g_ZoomRect.h;
        sprite->u = x % 64;
        sprite->v = g_ZoomRect.y;
        sprite->centerX = g_ZoomX - x;
        sprite->centerY = g_ZoomY - g_ZoomRect.y;
        sprite->x = g_ZoomX - 256;
        sprite->y = g_ZoomY - 120;
        x += g_ZoomRect.w / 2;
        sprite++;
    }
    g_ZoomStrips = i;
    g_WipeTime = 0;
    g_WipeLength = frames > 0 ? frames : 32;
}

void GuideUpdateGrow(void) {
    GuideSprite* sprite = &g_Wipe2D[g_WipeKind * 2];
    s16 scaleX, scaleY;

    if (g_WipeState == WIPE_NONE) {
        return;
    }
    g_WipeTime++;
    if (g_WipeTime < g_WipeLength) {
        if (g_WipeKind == 0) {
            scaleX = ONE - (ONE - g_ZoomWidth * ONE / g_ZoomRect.w) * g_WipeTime / g_WipeLength;
            scaleY = ONE - (ONE - g_ZoomHeight * ONE / g_ZoomRect.h) * g_WipeTime / g_WipeLength;
        } else {
            scaleX = ONE - (ONE - g_ZoomWidth * ONE / g_ZoomRect.w) * (g_WipeLength - g_WipeTime) / g_WipeLength;
            scaleY = ONE - (ONE - g_ZoomHeight * ONE / g_ZoomRect.h) * (g_WipeLength - g_WipeTime) / g_WipeLength;
        }
        if (scaleX > ONE) {
            scaleX = ONE;
        } else if (scaleX < 0) {
            scaleX = 0;
        }
        if (scaleY > ONE) {
            scaleY = ONE;
        } else if (scaleY < 0) {
            scaleY = 0;
        }
        scaleX = scaleX * (g_ZoomRect.w - 1) / g_ZoomRect.w;
        scaleY = scaleY * (g_ZoomRect.h - 1) / g_ZoomRect.h;
        sprite->scaleX = scaleX;
        sprite->scaleY = scaleY;
        sprite++;
        sprite->scaleX = scaleX;
        sprite->scaleY = scaleY;
    } else {
        sprite = &g_Wipe2D[(1 - g_WipeKind) * 2];
        sprite->tpage |= 16;
        sprite++;
        sprite->tpage |= 16;
    }
}

void GuideDrawGrow(void) {
    GuideSprite* sprite = &g_Wipe2D[g_WipeKind * 2];

    if (g_WipeState == WIPE_NONE) {
        return;
    }
    GuideDrawWipe2D(1 - g_WipeKind, 1);
    if (g_WipeTime < g_WipeLength) {
        GsSortSprite(sprite++, &g_OrderingTables[g_Buffer], 0);
        if (g_ZoomStrips) {
            GsSortSprite(sprite, &g_OrderingTables[g_Buffer], 0);
        }
    }
}

s32 GuideGrowRunning(void) {
    if (g_WipeTime <= g_WipeLength && g_WipeState != WIPE_NONE) {
        return 1;
    }
    GuideFreeWipes();
    return 0;
}
