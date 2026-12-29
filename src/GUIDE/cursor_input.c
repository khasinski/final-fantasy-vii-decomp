//! PSYQ=4.0 G=8 COMM=true O=2 CC1=2.6.3
#include "monster.h"
#include <libetc.h>

extern u32 g_Mouse1, g_Mouse2, g_MouseInput1, g_MouseInput2;
extern u16 g_Pad1, g_Pad2, g_Input1, g_Input2;
s16 g_CursorDrawX, g_CursorDrawY;
s32 g_PreviousCursorInput;

static inline void MoveCursor(GuideCursor* cursor, s8 dx, s8 dy) {
    cursor->x += dx;
    cursor->y += dy;
    if (cursor->x < cursor->bounds.x) {
        cursor->x = cursor->bounds.x;
    } else if (cursor->x > cursor->bounds.x + cursor->bounds.w) {
        cursor->x = cursor->bounds.x + cursor->bounds.w;
    }
    if (cursor->y < cursor->bounds.y) {
        cursor->y = cursor->bounds.y;
    } else if (cursor->y > cursor->bounds.y + cursor->bounds.h) {
        cursor->y = cursor->bounds.y + cursor->bounds.h;
    }
    g_CursorDrawX = cursor->x - cursor->hotX;
    g_CursorDrawY = cursor->y - cursor->hotY;
}

void GuidePollCursor(GuideCursor* cursor, s32 port) {
    u32 mouse;
    u32 buttons = 0;
    s32 held = 0;
    s32 pressed = 0;
    s8 dx, dy;

    switch (port) {
    case 1:
        mouse = g_Mouse1;
        buttons = g_MouseInput1;
        break;
    case 2:
        mouse = g_Mouse2;
        buttons = g_MouseInput2;
        break;
    default:
        mouse = 0;
        break;
    }
    if (mouse != 0) {
        if ((mouse & (MOUSEleft | MOUSEright)) == (MOUSEleft | MOUSEright)) {
            held = PADRdown | PADRright;
        } else if (mouse & MOUSEright) {
            held = PADRdown;
        } else if (mouse & MOUSEleft) {
            held = PADRright;
        }
        dx = mouse >> 16;
        dy = mouse >> 24;
        dx = dx * cursor->stepX / 32;
        dy = dy * cursor->stepY / 32;
        if ((cursor->state & 1) && (abs(dx) > 8 || abs(dy) > 8)) {
            if (dx > 0) {
                held |= PADLright;
                pressed |= PADLright;
            } else if (dx < 0) {
                held |= PADLleft;
                pressed |= PADLleft;
            }
            if (dy > 0) {
                held |= PADLdown;
                pressed |= PADLdown;
            } else if (dy < 0) {
                held |= PADLup;
                pressed |= PADLup;
            }
        }
        MoveCursor(cursor, dx, dy);
        if (port / 2) {
            g_Pad2 = held;
        } else {
            g_Pad1 = held;
        }
    } else if (cursor->state == 0) {
        // Both ports fall back to the first pad when there is no mouse input.
        dx = dy = 0;
        if (g_Pad1 & PADLleft) {
            dx = -4;
        } else if (g_Pad1 & PADLright) {
            dx = 4;
        }
        if (g_Pad1 & PADLup) {
            dy = -2;
        } else if (g_Pad1 & PADLdown) {
            dy = 2;
        }
        if (g_Pad1 & (PADL1 | PADL2 | PADR1 | PADR2)) {
            dx *= 4;
            dy *= 4;
        }
        MoveCursor(cursor, dx, dy);
    }
    if ((buttons & (MOUSEleft | MOUSEright)) == (MOUSEleft | MOUSEright)) {
        pressed |= PADRdown | PADRright;
    } else if (buttons & MOUSEright) {
        pressed |= PADRdown;
    } else if (buttons & MOUSEleft) {
        pressed |= PADRright;
    }
    // The two ports share this latch.
    if (g_PreviousCursorInput != pressed) {
        if (port / 2) {
            g_Input2 = pressed;
        } else {
            g_Input1 = pressed;
        }
    }
    g_PreviousCursorInput = pressed;
}
