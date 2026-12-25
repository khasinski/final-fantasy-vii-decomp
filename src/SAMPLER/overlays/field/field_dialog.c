//! PSYQ=3.3 CC1=2.6.3

#include <game.h>
#include <libetc.h>
#include "field/field_private.h"

// The text starts with the number of strings, then the offsets of all of them.
#define FIND_STRING(str, id)                                                                                           \
    str = g_FieldText;                                                                                                 \
    str += g_FieldText[(id) * 2 + 2];                                                                                  \
    str += g_FieldText[(id) * 2 + 3] << 8

static s32 FieldDialogIsMidRow(s16 window);

void FieldWindowResetAll(void) {
    s32 i;

    g_WindowCount = 0;
    for (i = 0; i < NUM_WINDOWS; i++) {
        FieldWindowReset(i);
    }
    if (g_FieldScripts->stringOffset != 0) {
        g_FieldText = (u8*)g_FieldScripts + g_FieldScripts->stringOffset;
    } else {
        g_FieldText = NULL;
    }
}

void FieldWindowReset(s16 window) {
    s32 i;

    if (window == 1) {
        g_WindowData[window].y = 8;
    } else {
        g_WindowData[window].y = 149;
    }
    g_WindowData[window].x = 8;
    g_WindowData[window].width = 304;
    g_WindowData[window].height = 73;
    g_WindowData[window].state = WSTATE_INIT;
    g_WindowData[window].style = WSTYLE_NORMAL;
    g_WindowData[window].currentWidth = 1;
    g_WindowData[window].currentHeight = 1;
    g_WindowData[window].preventClose = 0;
    for (i = 0; i < LEN(g_WindowData[window].values); i++) {
        g_WindowData[window].values[i] = NULL;
    }
}

void FieldWindowSetStateToClose(s16 window) {
    s32 i;

    g_WindowData[window].state = WSTATE_CLOSING;
    for (i = 0; i < LEN(g_WindowData[window].values); i++) {
        g_WindowData[window].values[i] = NULL;
    }
}

s32 FieldDialogSetStyleAndFlags(s16 window, s16 style, s16 preventClose) {
    g_WindowData[window].style = style;
    g_WindowData[window].preventClose = preventClose;
}

void FieldDialogSetValue(s16 window, s16 index, void* value) { g_WindowData[window].values[index] = value; }

void FieldDialogSetPosAndSize(s16 window, s16 x, s16 y, s16 width, s16 height) {
    g_WindowData[window].x = x;
    g_WindowData[window].y = y;
    g_WindowData[window].width = width;
    g_WindowData[window].height = height;
}

void FieldDialogMove(s16 window, s16 dx, s16 dy) {
    g_WindowData[window].x += dx;
    g_WindowData[window].y += dy;
}

s32 FieldDialogSetWindowHeight(s16 window, s16 height) { g_WindowData[window].height = height; }

s32 FieldDialogMessageUpdateStates(s16 window, s16 message) {
    switch (g_WindowData[window].state) {
    case WSTATE_INIT:
        if (g_FieldText == NULL) {
            FieldEventDebugError("No mes data!");
            return 1;
        }
        g_WindowData[window].currentWidth = g_WindowData[window].width / 4;
        g_WindowData[window].currentHeight = g_WindowData[window].height / 4;
        if (g_WindowData[window].currentHeight < WINDOW_MIN_SIZE) {
            g_WindowData[window].currentHeight = WINDOW_MIN_SIZE;
        }
        if (g_WindowData[window].currentWidth < WINDOW_MIN_SIZE) {
            g_WindowData[window].currentWidth = WINDOW_MIN_SIZE;
        }
        g_WindowData[window].textScrollY = 0;
        g_WindowData[window].stringLength = 0;
        FIND_STRING(g_WindowData[window].text, message);
        g_WindowCount++;
        g_WindowData[window].state = WSTATE_SHOW;
        break;
    case WSTATE_SHOW:
        g_WindowData[window].currentWidth += g_WindowData[window].width / 4;
        if (g_WindowData[window].currentWidth < WINDOW_MIN_SIZE) {
            g_WindowData[window].currentWidth = WINDOW_MIN_SIZE;
        }
        if (g_WindowData[window].width < g_WindowData[window].currentWidth) {
            g_WindowData[window].currentWidth = g_WindowData[window].width;
        }
        g_WindowData[window].currentHeight += g_WindowData[window].height / 4;
        if (g_WindowData[window].currentHeight < WINDOW_MIN_SIZE) {
            g_WindowData[window].currentHeight = WINDOW_MIN_SIZE;
        }
        if (g_WindowData[window].height < g_WindowData[window].currentHeight) {
            g_WindowData[window].currentHeight = g_WindowData[window].height;
        }
        if (g_WindowData[window].currentWidth == g_WindowData[window].width &&
            g_WindowData[window].currentHeight == g_WindowData[window].height) {
            g_WindowData[window].state = WSTATE_TXT;
        }
        break;
    case WSTATE_SCROLL_ROW:
        if (g_WindowData[window].textScrollY & 0xF) {
            g_WindowData[window].textScrollY -= 2;
            if (FieldDialogIsMidRow(window)) {
                if (g_pFieldState->pressedKeys & PAD_CIRCLE) {
                    while (FieldDialogIsMidRow(window)) {
                        g_WindowData[window].stringLength++;
                    }
                } else {
                    g_WindowData[window].stringLength++;
                }
            }
        } else {
            g_WindowData[window].state = WSTATE_TXT;
        }
        break;
    case WSTATE_TXT:
        if (g_WindowData[window].preventClose) {
            FIND_STRING(g_WindowData[window].text, message);
            g_WindowData[window].stringLength = 0;
            while (g_WindowData[window].text[g_WindowData[window].stringLength] != TEXT_END) {
                g_WindowData[window].stringLength++;
            }
            g_WindowData[window].state = WSTATE_WAIT_ROW;
        } else if (g_WindowData[window].isFull ||
                   g_WindowData[window].text[g_WindowData[window].stringLength] == TEXT_END) {
            g_WindowData[window].state = WSTATE_WAIT_ROW;
        } else if (g_pFieldState->pressedKeys & PAD_CIRCLE) {
            while (FieldDialogIsMidRow(window)) {
                g_WindowData[window].stringLength++;
            }
            g_WindowData[window].state = WSTATE_TXT;
        } else {
            g_WindowData[window].stringLength++;
        }
        break;
    case WSTATE_PAUSE_TXT:
    case WSTATE_WAIT_ROW:
        if (g_WindowData[window].preventClose) {
            FIND_STRING(g_WindowData[window].text, message);
            g_WindowData[window].stringLength = 0;
            while (g_WindowData[window].text[g_WindowData[window].stringLength] != TEXT_END) {
                g_WindowData[window].stringLength++;
            }
        } else if (g_pFieldState->pressedKeys & PAD_CIRCLE) {
            if (g_WindowData[window].isFull) {
                g_WindowData[window].state = WSTATE_SCROLL_ROW;
                g_WindowData[window].textScrollY -= 2;
            } else {
                g_WindowData[window].state = WSTATE_CLOSING;
            }
        }
        break;
    case WSTATE_CLOSE:
    case WSTATE_TXT_DONE:
    case WSTATE_CLOSING:
        if (g_WindowData[window].currentWidth >= WINDOW_MIN_SIZE) {
            g_WindowData[window].currentWidth -= g_WindowData[window].width / 4;
        } else {
            g_WindowData[window].currentWidth = WINDOW_MIN_SIZE;
        }
        if (g_WindowData[window].currentHeight >= WINDOW_MIN_SIZE) {
            g_WindowData[window].currentHeight -= g_WindowData[window].height / 4;
        } else {
            g_WindowData[window].currentHeight = WINDOW_MIN_SIZE;
        }
        if (g_WindowData[window].currentWidth <= WINDOW_MIN_SIZE &&
            g_WindowData[window].currentHeight <= WINDOW_MIN_SIZE) {
            g_WindowData[window].stringLength = 0;
            g_WindowData[window].state = WSTATE_INIT;
            g_WindowCount--;
            return 1;
        }
        break;
    }
    return 0;
}

// Whether the next character still belongs to the current row.
static s32 FieldDialogIsMidRow(s16 window) {
    if (g_WindowData[window].text[g_WindowData[window].stringLength] == TEXT_END) {
        return 0;
    }
    if (g_WindowData[window].text[g_WindowData[window].stringLength] != TEXT_NEWLINE) {
        return 1;
    }
    // the second byte of a two byte character
    if (g_WindowData[window].text[g_WindowData[window].stringLength - 1] == TEXT_FONT_PAGE5) {
        return 1;
    }
    if (g_WindowData[window].text[g_WindowData[window].stringLength - 1] == TEXT_FONT_PAGE4) {
        return 1;
    }
    if (g_WindowData[window].text[g_WindowData[window].stringLength - 1] == TEXT_FONT_PAGE3) {
        return 1;
    }
    if (g_WindowData[window].text[g_WindowData[window].stringLength - 1] == TEXT_FONT_PAGE2) {
        return 1;
    }
    if (g_WindowData[window].text[g_WindowData[window].stringLength - 1] == TEXT_FONT_PAGE1) {
        return 1;
    }
    return 0;
}
