//! PSYQ=3.3 CC1=2.6.3 G=8 COMM=true

#include <game.h>
#include <libetc.h>
#include "field/field_private.h"

// FieldDebugPage.state
enum { PAGE_SHOWN, PAGE_FREE, PAGE_HIDDEN };

// $gp data: the overlay has it in the main program's small data area
s16 g_FieldDebugRb;
s16 g_FieldDebugRChars;
s16 g_FieldDebugRLines;
s16 g_FieldDebugRDm;
u16 g_FieldDebugClut;

// Next free primitives of the buffer being filled.
#define CUR_CHAR (&g_FieldDebugChars[g_FieldDebugRb][g_FieldDebugRChars])
#define CUR_LINE (&g_FieldDebugLines[g_FieldDebugRb][g_FieldDebugRLines])

void FieldDebugInitBuffers(void) {
    s32 unused[8]; // room in the stack frame
    s32 i;
    u16 tpage;

    for (i = 0; i < LEN(g_FieldDebugPages); i++) {
        g_FieldDebugPages[i].state = PAGE_FREE;
    }
    g_FieldDebugRedraw = 1;
    g_FieldDebugRb = 0;
    g_FieldDebugCurPage = DEBUG_PAGE_ERROR;
    g_FieldDebugClut = getClut(MENU_CLUT_X, MENU_CLUT_Y + 7);
    for (i = 0; i < LEN(g_FieldDebugChars[0]); i++) {
        setSprt8(&g_FieldDebugChars[0][i]);
        setSprt8(&g_FieldDebugChars[1][i]);
        g_FieldDebugChars[0][i].clut = g_FieldDebugClut;
        g_FieldDebugChars[1][i].clut = g_FieldDebugClut;
        setShadeTex(&g_FieldDebugChars[0][i], 1);
        setShadeTex(&g_FieldDebugChars[1][i], 1);
    }
    for (i = 0; i < LEN(g_FieldDebugLines[0]); i++) {
        setLineF3(&g_FieldDebugLines[0][i]);
        setLineF3(&g_FieldDebugLines[1][i]);
    }
    tpage = getTPage(0, 0, MENU_TPAGE_X, MENU_TPAGE_Y);
    for (i = 0; i < LEN(g_FieldDebugModes[0]); i++) {
        SetDrawMode(&g_FieldDebugModes[0][i], 0, 0, tpage, NULL);
        SetDrawMode(&g_FieldDebugModes[1][i], 0, 0, tpage, NULL);
    }
}

static void FieldDebugPageSetCursorRow(s16 pageId, s16 row);
static void FieldDebugPageHide(s16 pageId);

void InitFieldDebugPages(void) {
    FieldDebugPageInit(DEBUG_PAGE_MENU, 200, 150, 116, 62);
    FieldDebugStringCopy(g_DebugText, "Author:");
    FieldDebugStringConcat(g_DebugText, g_FieldScripts->author);
    AddStrNextDebugRow(DEBUG_PAGE_MENU, g_DebugText);
    FieldDebugStringCopy(g_DebugText, "Event :");
    FieldDebugStringConcat(g_DebugText, g_FieldScripts->name);
    AddStrNextDebugRow(DEBUG_PAGE_MENU, g_DebugText);
    AddStrNextDebugRow(DEBUG_PAGE_MENU, "  Reset");
    AddStrNextDebugRow(DEBUG_PAGE_MENU, "  Go");
    AddStrNextDebugRow(DEBUG_PAGE_MENU, "  Stop");
    AddStrNextDebugRow(DEBUG_PAGE_MENU, "  Step");
    SetStrToDebugRow(DEBUG_PAGE_MENU, 6, "  Actor OFF");
    SetStrToDebugRow(DEBUG_PAGE_MENU, 7, "  Word  OFF");
    SetStrToDebugRow(DEBUG_PAGE_MENU, 8, "  Info  OFF");
    FieldDebugPageHide(DEBUG_PAGE_MENU);
    FieldDebugPageInit(DEBUG_PAGE_ACTOR, 8, 150, 108, 72);
    AddStrNextDebugRow(DEBUG_PAGE_ACTOR, g_FieldDebugActorLabel);
    FieldDebugPageHide(DEBUG_PAGE_ACTOR);
    FieldDebugPageInit(DEBUG_PAGE_WORD, 116, 150, 84, 92);
    AddStrNextDebugRow(DEBUG_PAGE_WORD, g_FieldDebugWordLabel);
    FieldDebugPageHide(DEBUG_PAGE_WORD);
    FieldDebugPageInit(DEBUG_PAGE_CTRL, 8, 32, 108, 72);
    AddStrNextDebugRow(DEBUG_PAGE_CTRL, g_FieldDebugActorLabel);
    FieldDebugPageHide(DEBUG_PAGE_CTRL);
    g_FieldDebugRunMode = DEBUG_RUN_GO;
    g_FieldDebugMenuCursor = 5;
    g_FieldDebugMenuFirstRow = 6;
    g_DebugActorFlags = 0;
    g_DebugLevel = 0;
    g_FieldDebugValueFlags = 0;
    g_DebugStepRequest = 0;
    g_FieldDebugCurPage = DEBUG_PAGE_MENU;
    FieldDebugPageSetCursorRow(DEBUG_PAGE_MENU, 5);
}

// Nothing calls this function, nor FieldDebugPageAddPos, FieldDebugPageAddSize, FieldDebugPageIsRender,
// FieldDebugRender, FieldDebugPageFree, FieldDebugStringSize and FieldDebugStringPartCopy.
// So the pages are never drawn.
s16 FieldDebugPageOpenFree(s16 x, s16 y, s16 width, s16 height) {
    s16 i;

    for (i = 0; i < LEN(g_FieldDebugPages); i++) {
        if (g_FieldDebugPages[i].state == PAGE_SHOWN) {
            continue;
        }
        FieldDebugPageSetPosSize(i, x, y, width, height);
        FieldDebugPageResetStrings(i);
        return i;
    }
    FieldDebugPageSetPosSize(0, x, y, width, height);
    FieldDebugPageResetStrings(0);
    return 0;
}

void FieldDebugPageInit(s16 pageId, s16 x, s16 y, s16 width, s16 height) {
    FieldDebugPageSetPosSize(pageId, x, y, width, height);
    if (g_FieldDebugPages[pageId].state != PAGE_HIDDEN) {
        FieldDebugPageResetStrings(pageId);
        return;
    }
    g_FieldDebugPages[pageId].state = PAGE_SHOWN;
    g_FieldDebugRedraw = 1;
}

void FieldDebugPageSetPosSize(s16 pageId, s16 x, s16 y, s16 width, s16 height) {
    g_FieldDebugPages[pageId].x = x;
    g_FieldDebugPages[pageId].y = y;
    g_FieldDebugPages[pageId].width = width;
    g_FieldDebugPages[pageId].height = height;
    g_FieldDebugRedraw = 1;
}

void FieldDebugPageAddPos(s16 pageId, s16 dx, s16 dy) {
    g_FieldDebugPages[pageId].x += dx;
    g_FieldDebugPages[pageId].y += dy;
    g_FieldDebugRedraw = 1;
}

void FieldDebugPageAddSize(s16 pageId, s16 dw, s16 dh) {
    g_FieldDebugPages[pageId].width += dw;
    g_FieldDebugPages[pageId].height += dh;
    g_FieldDebugRedraw = 1;
}

s32 FieldDebugPageIsRender(s16 pageId) { return g_FieldDebugPages[pageId].state == PAGE_SHOWN; }

void FieldDebugPageResetStrings(s16 pageId) {
    s32 i;

    for (i = 0; i < LEN(g_FieldDebugPages[pageId].text); i++) {
        g_FieldDebugPages[pageId].text[i][0] = 0;
    }
    g_FieldDebugPages[pageId].r = 63;
    g_FieldDebugPages[pageId].g = 63;
    g_FieldDebugPages[pageId].b = 63;
    g_FieldDebugPages[pageId].cursorRow = 0;
    g_FieldDebugPages[pageId].nextRow = 0;
    g_FieldDebugPages[pageId].state = PAGE_SHOWN;
    g_FieldDebugRedraw = 1;
}

inline void FieldDebugRenderClear(void) {
    g_FieldDebugRChars = 0;
    g_FieldDebugRLines = 0;
    g_FieldDebugRDm = 0;
    g_FieldDebugRb ^= 1;
}

static void FieldDebugRenderPage(s16 pageId);

void FieldDebugRender(OT_TYPE* ot) {
    s32 i;

    if (g_FieldDebugRedraw) {
        FieldDebugRenderClear();
        ClearOTag(g_FieldDebugOt[g_FieldDebugRb], LEN(g_FieldDebugOt[0]));
        for (i = 0; i < LEN(g_FieldDebugPages); i++) {
            if (g_FieldDebugPages[i].state == PAGE_SHOWN) {
                FieldDebugRenderPage(i);
            }
        }
        g_FieldDebugRedraw = 0;
    }
    addPrims(ot, &g_FieldDebugOt[g_FieldDebugRb][0], &g_FieldDebugOt[g_FieldDebugRb][NUM_DEBUG_PAGES]);
}

static void FieldDebugRenderString(s16 pageId, char* str, s32 x, s32 y);

static void FieldDebugRenderPage(s16 pageId) {
    s16 y;
    s16 i;

    if (g_FieldDebugRLines >= LEN(g_FieldDebugLines[0])) {
        return;
    }
    for (i = 0, y = g_FieldDebugPages[pageId].y + 2;
         y < g_FieldDebugPages[pageId].y + g_FieldDebugPages[pageId].height - 8; i++, y += 10) {
        FieldDebugRenderString(pageId, g_FieldDebugPages[pageId].text[i], g_FieldDebugPages[pageId].x + 2, y);
    }
    if (g_FieldDebugPages[pageId].cursorRow) {
        CUR_LINE->x0 = g_FieldDebugPages[pageId].x + 2;
        CUR_LINE->y0 = g_FieldDebugPages[pageId].y + (g_FieldDebugPages[pageId].cursorRow - 1) * 10 + 10;
        CUR_LINE->x1 = g_FieldDebugPages[pageId].x - 2 + g_FieldDebugPages[pageId].width;
        CUR_LINE->y1 = g_FieldDebugPages[pageId].y + (g_FieldDebugPages[pageId].cursorRow - 1) * 10 + 10;
        CUR_LINE->x2 = g_FieldDebugPages[pageId].x - 2 + g_FieldDebugPages[pageId].width;
        CUR_LINE->y2 = g_FieldDebugPages[pageId].y + (g_FieldDebugPages[pageId].cursorRow - 1) * 10;
        CUR_LINE->r0 = g_FieldDebugPages[pageId].r * 2;
        CUR_LINE->g0 = g_FieldDebugPages[pageId].g;
        CUR_LINE->b0 = g_FieldDebugPages[pageId].b >> 1;
        addPrim(&g_FieldDebugOt[g_FieldDebugRb][pageId], CUR_LINE);
        g_FieldDebugRLines++;

        CUR_LINE->x0 = g_FieldDebugPages[pageId].x + 2;
        CUR_LINE->y0 = g_FieldDebugPages[pageId].y + (g_FieldDebugPages[pageId].cursorRow - 1) * 10 + 10;
        CUR_LINE->x1 = g_FieldDebugPages[pageId].x + 2;
        CUR_LINE->y1 = g_FieldDebugPages[pageId].y + (g_FieldDebugPages[pageId].cursorRow - 1) * 10;
        CUR_LINE->x2 = g_FieldDebugPages[pageId].x - 2 + g_FieldDebugPages[pageId].width;
        CUR_LINE->y2 = g_FieldDebugPages[pageId].y + (g_FieldDebugPages[pageId].cursorRow - 1) * 10;
        CUR_LINE->r0 = g_FieldDebugPages[pageId].r * 4;
        CUR_LINE->g0 = g_FieldDebugPages[pageId].g * 2;
        CUR_LINE->b0 = g_FieldDebugPages[pageId].b >> 1;
        addPrim(&g_FieldDebugOt[g_FieldDebugRb][pageId], CUR_LINE);
        g_FieldDebugRLines++;
    } else {
        if (g_FieldDebugPages[pageId].nextRow) {
            i = g_FieldDebugPages[pageId].nextRow - 1;
        } else {
            i = (g_FieldDebugPages[pageId].height + 2) / 10 - 1;
        }
        CUR_LINE->x0 = g_FieldDebugPages[pageId].x + 2;
        CUR_LINE->y0 = g_FieldDebugPages[pageId].y + i * 10 + 10;
        CUR_LINE->x1 = g_FieldDebugPages[pageId].x - 2 + g_FieldDebugPages[pageId].width;
        CUR_LINE->y1 = g_FieldDebugPages[pageId].y + i * 10 + 10;
        CUR_LINE->x2 = g_FieldDebugPages[pageId].x - 2 + g_FieldDebugPages[pageId].width;
        CUR_LINE->y2 = g_FieldDebugPages[pageId].y + i * 10;
        CUR_LINE->r0 = g_FieldDebugPages[pageId].r >> 1;
        CUR_LINE->g0 = g_FieldDebugPages[pageId].g * 4;
        CUR_LINE->b0 = g_FieldDebugPages[pageId].b;
        addPrim(&g_FieldDebugOt[g_FieldDebugRb][pageId], CUR_LINE);
        g_FieldDebugRLines++;
    }
    CUR_LINE->x0 = g_FieldDebugPages[pageId].x;
    CUR_LINE->y0 = g_FieldDebugPages[pageId].y + g_FieldDebugPages[pageId].height;
    CUR_LINE->x1 = g_FieldDebugPages[pageId].x + g_FieldDebugPages[pageId].width;
    CUR_LINE->y1 = g_FieldDebugPages[pageId].y + g_FieldDebugPages[pageId].height;
    CUR_LINE->x2 = g_FieldDebugPages[pageId].x + g_FieldDebugPages[pageId].width;
    CUR_LINE->y2 = g_FieldDebugPages[pageId].y;
    if (pageId == g_FieldDebugCurPage) {
        CUR_LINE->r0 = g_FieldDebugPages[pageId].r >> 1;
        CUR_LINE->g0 = g_FieldDebugPages[pageId].g >> 1;
        CUR_LINE->b0 = g_FieldDebugPages[pageId].b >> 1;
    } else {
        CUR_LINE->r0 = g_FieldDebugPages[pageId].r;
        CUR_LINE->g0 = g_FieldDebugPages[pageId].g;
        CUR_LINE->b0 = g_FieldDebugPages[pageId].b;
    }
    addPrim(&g_FieldDebugOt[g_FieldDebugRb][pageId], CUR_LINE);
    g_FieldDebugRLines++;

    CUR_LINE->x0 = g_FieldDebugPages[pageId].x;
    CUR_LINE->y0 = g_FieldDebugPages[pageId].y + g_FieldDebugPages[pageId].height;
    CUR_LINE->x1 = g_FieldDebugPages[pageId].x;
    CUR_LINE->y1 = g_FieldDebugPages[pageId].y;
    CUR_LINE->x2 = g_FieldDebugPages[pageId].x + g_FieldDebugPages[pageId].width;
    CUR_LINE->y2 = g_FieldDebugPages[pageId].y;
    if (pageId == g_FieldDebugCurPage) {
        CUR_LINE->r0 = g_FieldDebugPages[pageId].r * 4;
        CUR_LINE->g0 = g_FieldDebugPages[pageId].g * 4;
        CUR_LINE->b0 = g_FieldDebugPages[pageId].b * 2;
    } else {
        CUR_LINE->r0 = g_FieldDebugPages[pageId].r * 2;
        CUR_LINE->g0 = g_FieldDebugPages[pageId].g * 2;
        CUR_LINE->b0 = g_FieldDebugPages[pageId].b * 2;
    }
    addPrim(&g_FieldDebugOt[g_FieldDebugRb][pageId], CUR_LINE);
    g_FieldDebugRLines++;
    addPrim(&g_FieldDebugOt[g_FieldDebugRb][pageId], &g_FieldDebugModes[g_FieldDebugRb][g_FieldDebugRDm]);
    g_FieldDebugRDm++;
}

static void FieldDebugRenderString(s16 pageId, char* str, s32 x, s32 y) {
    s16 code;

    while (*str) {
        if (x > g_FieldDebugPages[pageId].x + g_FieldDebugPages[pageId].width - 8) {
            break;
        }
        if (g_FieldDebugRChars >= LEN(g_FieldDebugChars[0])) {
            break;
        }
        switch (*str) {
        case ' ':
            code = 0x30;
            break;
        case ':':
            code = 0xAF;
            break;
        case '.':
            code = 0xB2;
            break;
        case '+':
            code = 0xB3;
            break;
        case '/':
            code = 0xAE;
            break;
        case '-':
            code = 0xA5;
            break;
        case '*':
            code = 0xCF;
            break;
        case '!':
            code = 0xA9;
            break;
        case '?':
            code = 0xAB;
            break;
        case '=':
            code = 0xD1;
            break;
        case '#':
            code = 0x0E;
            break;
        case '>':
            code = 0x1E;
            break;
        default:
            if (*str < ':') {
                code = *str - 14;
            } else if (*str >= 'a') {
                code = *str + 0x53;
            } else {
                code = *str + 0x73;
            }
            break;
        }
        str++;
        setUV0(CUR_CHAR, (code & 0xF) * 8 - 128, ((code >> 1) & 0x78) - 128);
        setXY0(CUR_CHAR, x, y);
        addPrim(&g_FieldDebugOt[g_FieldDebugRb][pageId], CUR_CHAR);
        g_FieldDebugRChars++;
        x += 8;
    }
}

s32 AddStrNextDebugRow(s16 pageId, const char* msg) {
    FieldDebugStringCopy(g_FieldDebugPages[pageId].text[g_FieldDebugPages[pageId].nextRow], msg);
    g_FieldDebugPages[pageId].nextRow++;
    if (g_FieldDebugPages[pageId].nextRow > (g_FieldDebugPages[pageId].height - 8) / 10) {
        g_FieldDebugPages[pageId].nextRow = 0;
    }
    g_FieldDebugRedraw = 1;
    return 1;
}

s32 SetStrToDebugRow(s16 pageId, s16 row, const char* str) {
    FieldDebugStringCopy(g_FieldDebugPages[pageId].text[row], str);
    g_FieldDebugRedraw = 1;
    return 1;
}

static void FieldDebugPageSetCursorRow(s16 pageId, s16 row) {
    g_FieldDebugPages[pageId].cursorRow = row;
    g_FieldDebugRedraw = 1;
}

void FieldDebugPageSetColor(s16 pageId, u8 r, u8 g, u8 b) {
    if (g_FieldDebugPages[pageId].state == PAGE_SHOWN) {
        g_FieldDebugPages[pageId].r = r;
        g_FieldDebugPages[pageId].g = g;
        g_FieldDebugPages[pageId].b = b;
        g_FieldDebugRedraw = 1;
    }
}

void FieldDebugPageFree(s16 pageId) {
    g_FieldDebugPages[pageId].state = PAGE_FREE;
    g_FieldDebugRedraw = 1;
}

static void FieldDebugPageHide(s16 pageId) {
    g_FieldDebugPages[pageId].state = PAGE_HIDDEN;
    g_FieldDebugRedraw = 1;
}

void FieldDebugStringCopy(char* dst, const char* src) {
    if (*src) {
        do {
            *dst++ = *src++;
        } while (*src != '\0');
    }
    *dst = '\0';
}

void FieldDebugStringConcat(char* dest, const char* src) {
    if (*dest != '\0') {
        while (*++dest != '\0') {
        }
    }
    if (*src != '\0') {
        do {
            *dest++ = *src++;
        } while (*src != '\0');
    }
    *dest = '\0';
}

s32 FieldDebugStringSize(char* src) {
    s32 len = 0;

    while (*src != '\0') {
        src++;
        len++;
    }
    return len;
}

void FieldDebugStringPartCopy(char* dst, char* src, s32 len) {
    s32 i;
    for (i = len - 1; i != -1; i--) {
        *dst = *src;
        src++;
        dst++;
    }
}

void FieldDebugStringHex1(s32 value, char* msgOut) {
    msgOut[1] = '\0';
    msgOut[0] = g_FieldDebugDigits[value & 0xF];
}

void FieldDebugStringHex2(s32 value, char* msgOut) {
    msgOut[2] = '\0';
    msgOut[0] = g_FieldDebugDigits[(value & 0xF0) >> 4];
    msgOut[1] = g_FieldDebugDigits[value & 0xF];
}

void FieldDebugStringHex4(s32 value, char* msgOut) {
    msgOut[4] = '\0';
    msgOut[0] = g_FieldDebugDigits[(value & 0xF000) >> 12];
    msgOut[1] = g_FieldDebugDigits[(value & 0xF00) >> 8];
    msgOut[2] = g_FieldDebugDigits[(value & 0xF0) >> 4];
    msgOut[3] = g_FieldDebugDigits[value & 0xF];
}

void FieldDebugScriptsStub(FieldScriptHeader* fieldScripts) {}

void DebugPrintToFieldWindow(const char* str) {}

void FieldEventDebugError(const char* errmsg) {
    FieldDebugPageInit(DEBUG_PAGE_ERROR, 100, 100, 150, 12);
    FieldDebugPageSetColor(DEBUG_PAGE_ERROR, 127, 0, 0);
    AddStrNextDebugRow(DEBUG_PAGE_ERROR, errmsg);
    g_FieldDebugErrorShown = 1;
    g_FieldDebugRunMode = DEBUG_RUN_STOP;
}
