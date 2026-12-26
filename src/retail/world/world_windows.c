//! PSYQ=3.3 CC1=2.6.3
// The only window of the world map.
#include "world_private.h"
#include <main/sysmenu.h>
#include "field/field_private.h"

extern s16 g_WorldQuestionFirst; // lines which can be chosen
extern s16 g_WorldQuestionLast;
extern s16 g_WorldQuestionAnswer;

void DialogResetAll(void);
s32 DialogUpdateAsk(u8 window, u8 message, u8 first, u8 last, s16* answer);
s32 DialogUpdateMessage(u8 window, u8 message);
void DialogSetStyleAndFlags(s16 window, s16 mode, s16 permanent); // the mode is u8 there, but the call differs
void DialogSetPosAndSize(s16 window, s16 x, s16 y, s16 width, s16 height);
s32 DialogClose(s16 window);

void WorldDialogInit(FieldScriptHeader* scripts) {
    g_WindowToEntity[0] = NO_ENTITY;
    g_CurrentEntity = NO_ENTITY;
    g_FieldScripts = scripts;
    scripts->stringOffset = 8; // the messages follow the two words of g_WorldMessages
    DialogResetAll();
    g_pFieldState = &g_FieldState;
}

void WorldDialogShowMessage(s16 message) {
    if (g_WindowData[0].state == WSTATE_INIT) {
        g_WorldQuestionLast = 0;
        g_WorldQuestionFirst = 0;
        DialogUpdateMessage(0, message);
    }
}

void WorldDialogShowQuestion(s16 message, s16 first, s16 last) {
    if (g_WindowData[0].state == WSTATE_INIT) {
        g_WorldQuestionFirst = first;
        g_WorldQuestionLast = last;
        DialogUpdateAsk(0, message, g_WorldQuestionFirst, g_WorldQuestionLast, &g_WorldQuestionAnswer);
    }
}

s32 WorldDialogIsOpen(void) { return g_WindowData[0].state != WSTATE_INIT; }

s32 WorldDialogClose(void) {
    if ((g_WindowData[0].state != WSTATE_INIT) && (g_WindowData[0].state != WSTATE_CLOSING)) {
        DialogClose(0);
    }

    return g_WindowData[0].state != WSTATE_INIT;
}

void WorldDialogUpdate(void) {
    FieldState* field;
    s32 buttons;
    s32 lastRaw;
    s32 last;

    if (g_WindowData[0].state == WSTATE_INIT) {
        return;
    }
    // Unlike in the field the raw keys follow the configuration of the buttons too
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
        DialogUpdateAsk(0, 0, g_WorldQuestionFirst, g_WorldQuestionLast, &g_WorldQuestionAnswer);
    } else {
        DialogUpdateMessage(0, 0);
    }
    SystemMenuDrawDialog(g_WindowData, 1, g_WorldOt, WorldGetCurrRenderBufferId() == 0);
}

s16 WorldDialogGetAnswer(void) { return g_WindowData[0].state == WSTATE_INIT ? g_WorldQuestionAnswer : -1; }

void WorldDialogSetPosAndSize(RECT* window) {
    if (window != NULL) {
        DialogSetPosAndSize(0, window->x, window->y, window->w, window->h);
    }
}

void WorldDialogSetStyle(s32 mode, s32 permanent) { DialogSetStyleAndFlags(0, mode, permanent); }
