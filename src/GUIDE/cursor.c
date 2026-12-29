//! PSYQ=4.0 G=8 COMM=true O=2 CC1=2.6.3
#include "monster.h"
#include "frame.h"

s16 g_CursorDrawX, g_CursorDrawY;

void GuideInitScreenCursor(GuideCursor* cursor, s32 state, s32 x, s32 y, s16 width, s16 height) {
    DISPENV env;

    cursor->state = state;
    cursor->x = x;
    cursor->y = y;
    cursor->hotX = 0;
    cursor->hotY = 0;
    cursor->width = width;
    cursor->height = height;
    g_CursorDrawX = cursor->x;
    g_CursorDrawY = cursor->y;
    GetDispEnv(&env);
    cursor->bounds = env.disp;
    cursor->bounds.x = 0;
    cursor->bounds.y = 0;
    cursor->stepX = 32;
    cursor->stepY = 32;
    cursor->points = NULL;
    cursor->pointCount = 0;
}

void GuideInitCursor(GuideCursor* cursor, s32 visible, s32 x, s32 y, s16 width, s16 height, s16 hotX, s16 hotY) {
    DISPENV env;

    cursor->state = visible;
    cursor->x = x;
    cursor->y = y;
    cursor->hotX = hotX;
    cursor->hotY = hotY;
    cursor->width = width;
    cursor->height = height;
    g_CursorDrawX = x - hotX;
    g_CursorDrawY = y - hotY;
    GetDispEnv(&env);
    cursor->bounds = env.disp;
    cursor->stepX = 32;
    cursor->stepY = 32;
    // Keep eight scanlines clear at each edge of the display.
    cursor->bounds.x = hotX;
    cursor->bounds.y = hotY + 8;
    cursor->bounds.w -= width;
    cursor->bounds.h -= 16;
    cursor->bounds.h -= height;
    cursor->points = NULL;
    cursor->pointCount = 0;
}

void GuideSetCursorBounds(GuideCursor* cursor, RECT bounds) { cursor->bounds = bounds; }

void GuideSetCursorCorners(GuideCursor* cursor, s16 x, s16 y, s16 x2, s16 y2) {
    cursor->bounds.x = x;
    cursor->bounds.y = y;
    cursor->bounds.w = x2 - x > 0 ? x2 - x : x - x2;
    cursor->bounds.h = y2 - y > 0 ? y2 - y : y - y2;
}

void GuideSetCursorPoints(GuideCursor* cursor, GuideCursorPoint* points, s32 count) {
    cursor->points = points;
    cursor->pointCount = count;
}

void GuideSetCursorPos(GuideCursor* cursor, s32 x, s32 y) {
    cursor->x = x;
    cursor->y = y;
    g_CursorDrawX = cursor->x - cursor->hotX;
    g_CursorDrawY = cursor->y - cursor->hotY;
}

void GuideUpdateCursor(GuideCursor* cursor, s32 selection) {
    // The original checks only the upper bound.
    if (selection < cursor->pointCount && cursor->points != NULL) {
        cursor->x = cursor->points[selection].x;
        cursor->y = cursor->points[selection].y;
        g_CursorDrawX = cursor->x - cursor->hotX;
        g_CursorDrawY = cursor->y - cursor->hotY;
    }
}

void GuideSetCursorHotspot(GuideCursor* cursor, s32 x, s32 y) {
    cursor->hotX = x;
    cursor->hotY = y;
}

void GuideSetCursorStep(GuideCursor* cursor, s32 x, s32 y) {
    cursor->stepX = x;
    cursor->stepY = y;
}

s32 GuideInputType(s32 port) {
    if (g_PadPackets[port].status == 0) {
        return g_PadPackets[port].id >> 4;
    }
    return 0;
}
