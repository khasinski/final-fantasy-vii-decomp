//! PSYQ=3.5 O=1 G=8 COMM=true
#include "wipe.h"
#include <libetc.h>

// The old page folds up to the middle of the rectangle like a turning sheet, and the new one unfolds there.
// GuideBeginZoom sets the rectangles of this wipe and of the one in wipe_grow.c.

enum { ZOOM_LEFT = 4, ZOOM_RIGHT = 6 };

s32 rcos(s32 angle);
s32 rsin(s32 angle);

void GuideBeginZoom(ZoomRects* rects) {
    g_ZoomRect.x = rects->screen.x;
    g_ZoomRect.y = rects->screen.y;
    g_ZoomRect.w = rects->screen.w;
    g_ZoomRect.h = rects->screen.h;
    g_ZoomX = rects->thumbnail.x;
    g_ZoomY = rects->thumbnail.y;
    g_ZoomWidth = rects->thumbnail.w;
    g_ZoomHeight = rects->thumbnail.h;
}

void GuideStartFold(s32 frames, s32 kind) {
    GuideSprite* sprite;
    s32 front, back;
    s16 x, y;

    if (kind == ZOOM_RIGHT) {
        g_WipeKind = ZOOM_RIGHT;
        front = 0;
        back = 16;
    } else {
        g_WipeKind = ZOOM_LEFT;
        front = 16;
        back = 0;
    }
    GuideInitWipe2D();
    if (g_WipeState == WIPE_NONE) {
        return;
    }
    g_ZoomRect.w = 512 - g_ZoomRect.x * 2;
    sprite = g_Wipe2D;
    sprite->tpage = front + 8;
    sprite++;
    sprite->tpage = back + 12;
    sprite++;
    x = g_ZoomRect.x + g_ZoomRect.w / 2;
    y = g_ZoomRect.y + g_ZoomRect.h / 2;
    sprite->tpage = front + 12;
    sprite->width = g_ZoomRect.w / 2;
    sprite->height = g_ZoomRect.h;
    sprite->u = x % 64;
    sprite->v = g_ZoomRect.y;
    sprite->centerX = 0;
    sprite->centerY = y - g_ZoomRect.y;
    sprite->x = x - 256;
    sprite->y = y - 120;
    sprite->scaleY = (g_ZoomRect.h - 1) * ONE / g_ZoomRect.h;
    sprite++;
    sprite->tpage = back + 8;
    sprite->width = g_ZoomRect.w / 2;
    sprite->height = g_ZoomRect.h;
    sprite->u = g_ZoomRect.x % 64;
    sprite->v = g_ZoomRect.y;
    sprite->centerX = x - g_ZoomRect.x;
    sprite->centerY = y - g_ZoomRect.y;
    sprite->x = x - 257;
    sprite->y = y - 120;
    sprite->scaleY = (g_ZoomRect.h - 1) * ONE / g_ZoomRect.h;
    g_WipeTime = 0;
    g_WipeOpenTime = -1;
    g_WipeLength = frames > 1 ? frames / 2 : 16;
}

void GuideUpdateFold(void) {
    s16 scale;

    if (g_WipeState == WIPE_NONE) {
        return;
    }
    if (g_WipeOpenTime < 0) {
        g_WipeTime++;
        if (g_WipeTime == g_WipeLength) {
            g_WipeOpenTime = 0;
        }
    } else {
        g_WipeOpenTime++;
    }
    if (g_WipeOpenTime < 0) {
        scale = rcos(g_WipeTime * 1024 / g_WipeLength);
    } else if (g_WipeOpenTime < g_WipeLength) {
        scale = rsin(g_WipeOpenTime * 1024 / g_WipeLength);
    } else {
        scale = (g_ZoomRect.w - 1) * ONE / g_ZoomRect.w;
    }
    if (scale > (g_ZoomRect.w - 1) * ONE / g_ZoomRect.w) {
        scale = (g_ZoomRect.w - 1) * ONE / g_ZoomRect.w;
    }
    if (g_WipeKind == ZOOM_RIGHT) {
        if (g_WipeOpenTime >= 0) {
            if (scale > (g_ZoomRect.w - 2) * ONE / g_ZoomRect.w) {
                scale = (g_ZoomRect.w - 2) * ONE / g_ZoomRect.w;
            }
            g_Wipe2D[2].scaleX = 0;
            g_Wipe2D[3].scaleX = scale;
        } else {
            g_Wipe2D[2].scaleX = scale;
            g_Wipe2D[3].scaleX = 0;
        }
    } else {
        if (g_WipeOpenTime < 0) {
            g_Wipe2D[2].scaleX = 0;
            g_Wipe2D[3].scaleX = scale;
        } else {
            g_Wipe2D[2].scaleX = scale;
            g_Wipe2D[3].scaleX = 0;
        }
    }
}

void GuideDrawFold(void) {
    if (g_WipeState != WIPE_NONE) {
        GuideDrawWipe2D(0, 1);
        GuideDrawWipe2D(1, 0);
    }
}

s32 GuideFoldRunning(void) {
    if (g_WipeOpenTime < g_WipeLength + 1 && g_WipeState != WIPE_NONE) {
        return 1;
    }
    GuideFreeWipes();
    return 0;
}
