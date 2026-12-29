//! PSYQ=3.5 O=1 G=8 COMM=true
#include "window.h"

extern u8 g_Space[];
extern u8 g_QuestionMark[];

s32 GuideTextEscape(GuideWindow* window, u8* text) {
    GuideListOps* ops = window->list->ops;
    GuideListCursor* cursor = &window->list->cursor;
    s32 length;
    u8 style;

    text += 2;
    switch (text[-1]) {
    case 'f':
        ops->setColors(cursor, *text, -1);
        length = 3;
        break;
    case 'b':
        ops->setColors(cursor, -1, *text);
        length = 3;
        break;
    case 'a':
    case 'j':
        length = 3;
        break;
    case 'o':
        if (window->listCommand) {
            window->listCommand(window->list, LIST_INSERT, *text - 1);
            style = ops->style(cursor);
            ops->setStyle(cursor, style | 0x10);
            ops->put(cursor, g_Space);
            ops->setStyle(cursor, style);
        } else {
            ops->put(cursor, g_QuestionMark);
        }
        length = 3;
        break;
    case 'd':
    case 'l':
    case 'r':
    case 'u':
        length = 2;
        break;
    default:
        length = 0;
        break;
    }
    window->textOffset += length;
    return length;
}

#define DOUBLE_BYTE(c) (((c) >= 0x81 && (c) <= 0x9F) || ((c) >= 0xE0 && (c) <= 0xFC))

s32 GuidePutCharacter(GuideWindow* window, u8* text) {
    s32 cell;

    if (*text == '~') {
        text += GuideTextEscape(window, text);
    }
    if (window->list->ops->needsWrap(&window->list->cursor, text)) {
        if (window->list->ops->wrap(&window->list->cursor)) {
            return 1;
        }
    }
    cell = window->list->ops->put(&window->list->cursor, text);
    if (cell != -1 && window->listCommand) {
        window->listCommand(window->list, LIST_REMOVE, cell);
        if (DOUBLE_BYTE(*text)) {
            window->listCommand(window->list, LIST_REMOVE, cell + 1);
        }
    }
    if (DOUBLE_BYTE(*text) || *text == '_') {
        window->textOffset++;
    }
    if (*text == '@') {
        window->textOffset += 2;
    }
    window->textOffset++;
    return 0;
}

s32 GuidePrintText(GuideWindow* window, u8* text, s32 frame) {
    u8* current;

    if (frame <= 0) {
        window->textOffset = 0;
    }
    if (!window->interval || (window->pressed & window->skipMask) || frame < 0) {
        while (*(current = text + window->textOffset)) {
            if (GuidePutCharacter(window, current) == 1) {
                window->pressed = 0;
                return 1;
            }
        }
        window->pressed = 0;
        return 0;
    }
    current = text + window->textOffset;
    if (!*current) {
        if (frame % window->interval == window->interval - 1) {
            return 0;
        }
        return !(window->held & window->fastMask);
    }
    if (frame % window->interval == 0 || (window->held & window->fastMask)) {
        GuidePutCharacter(window, current);
    }
    return 1;
}

typedef u8* (*GuideTextSource)(GuideWindow*);

s32 GuideTextCommand(GuideWindow* window, GuideTextSource* args, s32 frame) {
    return GuidePrintText(window, args[0](window), frame);
}

void GuidePrintLabel(GuideWindow* window, char* text) { GuidePrintText(window, (u8*)text, -1); }

void GuidePrintNow(GuideWindow* window, u8* text) { GuidePrintText(window, text, -1); }
