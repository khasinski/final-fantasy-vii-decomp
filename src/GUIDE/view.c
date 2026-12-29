//! PSYQ=3.5 O=1 G=8 COMM=true
#include "window.h"
#include <libgs.h>

extern GsOT g_OrderingTables[2];
extern s32 g_Buffer, g_Width, g_Height;
void GuideDrawBorder(GuideBorder* border, GsOT* table, u16 depth);

enum { LIST_DOUBLE_BORDER = 1, LIST_SIZE_BORDER = 2, LIST_RESERVE_ROW = 0x40 };
enum { SHOW_PARENT = 1 };

void GuideOpenList(GuideWindow* window, GuideList* list) {
    GuideListCursor* cursor = &list->cursor;

    window->list = list;
    if (!list->sound) {
        list->sound = GuideScriptNoOp;
    }
    list->ops->init(cursor, list->ops);
    list->ops->grid(cursor, list->x, list->y, list->columns, list->rows, list->depth);
    list->ops->bounds(cursor, list->left, list->top, list->right, list->bottom);
    list->ops->configure(cursor, list->flags, list->options);
    list->ops->setColors(cursor, list->foreground, list->background);
    list->ops->setStyle(cursor, list->style);
    window->line = 0;
    window->frame = 0;
    if (list->flags & LIST_SIZE_BORDER) {
        list->border.x = list->x - 4 - g_Width / 2;
        list->border.y = list->y - 4 - g_Height / 2;
        list->border.width = list->columns * list->ops->columnWidth(cursor) + 8;
        list->border.height = list->rows * list->ops->rowHeight(cursor) + 8;
        if (list->flags & LIST_RESERVE_ROW) {
            list->border.height -= list->ops->rowHeight(cursor);
        }
    }
    if (window->listCommand) {
        window->listCommand(list, LIST_CLEAR, 0);
    }
    list->callbacks->init(window, list->config);
    if (list->open) {
        list->open(window, list);
    }
}

void GuideOpenWindow(GuideWindow* window, GuideList* list) {
    window->stackDepth = 0;
    GuideOpenList(window, list);
}

void GuideOpenWindowScript(GuideWindow* window, GuideList* list, GuideLine* script) {
    GuideLine* original = list->config->script;
    list->config->script = script;
    GuideOpenWindow(window, list);
    list->config->script = original;
}

void GuideCloseWindow(GuideWindow* window) { window->list = NULL; }

void GuideUpdateWindow(GuideWindow* window) {
    if (window->list) {
        if (window->list->update) {
            window->list->update(window, window->list);
        }
        // The callback can close or replace the active list.
        if (window->list) {
            window->list->callbacks->update(window, window->list->config);
            if (window->listCommand) {
                window->listCommand(window->list, LIST_UPDATE, 0);
            }
        }
    }
}

static inline void DrawList(GuideWindow* window, GuideList* list) {
    if (window->listCommand) {
        window->listCommand(list, LIST_DRAW, 0);
    }
    list->ops->draw(&list->cursor);
    if (list->draw) {
        list->draw(window, list);
    }
    if (list->border.width) {
        GuideDrawBorder(&list->border, &g_OrderingTables[g_Buffer], list->depth);
        if (list->flags & LIST_DOUBLE_BORDER) {
            GuideDrawBorder(&list->border, &g_OrderingTables[g_Buffer], list->depth);
        }
    }
}

void GuideDrawWindow(GuideWindow* window) {
    s32 i;
    GuideList* list;
    if (window->list) {
        list = window->list;
        DrawList(window, list);
        for (i = window->stackDepth - 1; i >= 0; i--) {
            list = window->stack[i].list;
            if (list != window->list && (window->stack[i].flags & SHOW_PARENT)) {
                DrawList(window, list);
            }
        }
    }
}
