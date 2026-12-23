//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include <common.h>

extern u32 g_SnowButtons;
extern u32 g_SnowPrevButtons;
extern u32 g_SnowPressedButtons;
extern u32 g_SnowRepeatButtons;
extern s32 g_SnowRepeatTimer;

u32 InputReadPadsRaw(s32 id);

void SnowReadPad(void) {
    u32 buttons;
    u32 prev;

    g_SnowPrevButtons = g_SnowButtons;
    buttons = InputReadPadsRaw(0);
    prev = g_SnowPrevButtons;
    g_SnowButtons = buttons;
    g_SnowPressedButtons = (prev ^ buttons) & buttons;
    if (prev != buttons) {
        g_SnowRepeatTimer = 0;
    }
    g_SnowRepeatButtons = (g_SnowRepeatTimer == 0 || g_SnowRepeatTimer >= 16) ? buttons : 0;
    g_SnowRepeatTimer++;
}
