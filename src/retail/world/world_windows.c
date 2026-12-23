//! PSYQ=3.3 CC1=2.6.3
// The only window of the world map.
#include "world_private.h"
#include <main/sysmenu.h>

#define NO_ENTITY 0xFF
extern s16 g_WorldQuestionFirst; // lines which can be chosen
extern s16 g_WorldQuestionLast;
extern s16 g_WorldQuestionAnswer;

u32 InputReadPads(void);
void WmDialog0ResetAndPointerInit(void);
s32 WmDialogSetAskToShow(u8 window, u8 message, u8 first, u8 last, s16* answer);
s32 WmDialogSetMessageToShow(u8 window, u8 message);
void WmDialogSetModeAndPermanency(s16 window, s16 mode, s16 permanent);
void WmDialogSetPosAndSize(s16 window, s16 x, s16 y, s16 width, s16 height);
s32 WmDialogSetWindowToCloseIfPossible(s16 window);

void WmDialogsInit(FieldScriptHeader* scripts) {
    g_WindowToEntity[0] = NO_ENTITY;
    g_CurrentEntity = NO_ENTITY;
    g_FieldScripts = scripts;
    scripts->stringOffset = 8;
    WmDialog0ResetAndPointerInit();
    g_pFieldState = &g_FieldState;
}

void WmDialogSetMessageToShowForId0(u8 message) {
    if (g_WindowData[0].state == WSTATE_INIT) {
        g_WorldQuestionLast = 0;
        g_WorldQuestionFirst = 0;
        WmDialogSetMessageToShow(0, message);
    }
}

void WmDialogSetAskToShowForId0(s32 message, s16 first, s16 last) {
    if (g_WindowData[0].state == WSTATE_INIT) {
        g_WorldQuestionFirst = first;
        g_WorldQuestionLast = last;
        WmDialogSetAskToShow(0, message, g_WorldQuestionFirst, g_WorldQuestionLast, &g_WorldQuestionAnswer);
    }
}

s32 WmDialogIsWindowWithId0Showing(void) { return g_WindowData[0].state != WSTATE_INIT; }

s32 WmDialogSetWindowWithId0ToClose(void) {
    if ((g_WindowData[0].state != WSTATE_INIT) && (g_WindowData[0].state != WSTATE_CLOSING)) {
        WmDialogSetWindowToCloseIfPossible(0);
    }

    return g_WindowData[0].state != WSTATE_INIT;
}

void WmDialogUpdate(void) {
    FieldState* field;
    s32 buttons;
    s32 lastRaw;
    s32 last;

    if (g_WindowData[0].state == WSTATE_INIT) {
        return;
    }
    buttons = InputReadPads();
    field = g_pFieldState;
    lastRaw = field->activeKeysRaw;
    field->activeKeysRaw = buttons;
    field->pressedKeysRaw = buttons & ~lastRaw;
    buttons = InputReadPads();
    field = g_pFieldState;
    last = field->activeKeys;
    field->activeKeys = buttons;
    field->pressedKeys = buttons & ~last;
    if (g_WorldQuestionFirst || g_WorldQuestionLast) {
        WmDialogSetAskToShow(0, 0, g_WorldQuestionFirst, g_WorldQuestionLast, &g_WorldQuestionAnswer);
    } else {
        WmDialogSetMessageToShow(0, 0);
    }
    SystemMenuDrawDialog(g_WindowData, 1, g_WorldOt, WmGetCurrRenderBufferId() == 0);
}

s16 WmDialogGetAskResult(void) { return g_WindowData[0].state == WSTATE_INIT ? g_WorldQuestionAnswer : -1; }

void WmDialogSetPosAndSizeForId0(RECT* window) {
    if (window != NULL) {
        WmDialogSetPosAndSize(0, window->x, window->y, window->w, window->h);
    }
}

void WmDialogSetModeAndPermanencyForId0(s16 mode, s16 permanent) { WmDialogSetModeAndPermanency(0, mode, permanent); }
