//! CC1=2.6.3 ASPSX=2.05 G=8 COMM=true O=1
#include "window.h"

void GuideUpdateListItem(GuideList* list, s32 index) {
    GuideListItem* item = &list->items[index];
    s32 first;

    if (item->row == -1) {
        return;
    }
    first = list->ops->firstRow(&list->cursor);
    if (item->row < first || item->row >= first + list->rows) {
        item->row = -1;
        return;
    }
    item->anim.x = item->entry->x + list->ops->columnWidth(&list->cursor) * item->column + list->x;
    item->anim.y =
        item->entry->y + (item->row - first) * list->ops->rowHeight(&list->cursor) + list->y - list->cursor.scrollY;
    if (item->entry->update) {
        item->entry->update(item->entry, &item->anim);
    } else {
        item->anim.advance(&item->anim, ANIM_LOOP);
    }
}

void GuideDrawListItem(GuideList* list, s32 index) {
    GuideListItem* item = &list->items[index];

    if (item->row != -1) {
        if (item->entry->draw) {
            item->entry->draw(item->entry, &item->anim);
        } else {
            item->anim.draw(&item->anim);
        }
    }
}

void GuideListCommand(GuideList* list, s32 command, s32 index) {
    s32 i;
    GuideListItem* item;
    GuideListEntry* entry;
    s32 first, rows, row, column;

    if (!list) {
        return;
    }
    switch (command) {
    case LIST_CLEAR:
        for (i = 0; i < list->count; i++) {
            list->items[i].row = -1;
        }
        break;

    case LIST_INSERT:
        first = list->ops->firstRow(&list->cursor);
        rows = list->rows;
        for (i = 0; i < list->count; i++) {
            item = &list->items[i];
            if (item->row == -1 || item->row < first || item->row >= first + rows) {
                break;
            }
        }
        if (i == list->count) {
            return;
        }
        row = list->ops->row(&list->cursor);
        column = list->ops->column(&list->cursor);
        item->row = list->ops->firstRow(&list->cursor) + row;
        item->column = column;
        entry = &list->entries[index];
        item->entry = entry;
        GuideInitAnim(&item->anim, (AnimFile*)(entry->data + entry->data[entry->index * 2] / 4));
        entry->item = &item->anim;
        if (entry->clutX != -1) {
            item->anim.setPalette(&item->anim, entry->clutX, entry->clutY);
        }
        if (entry->texture != -1) {
            item->anim.setTexture(&item->anim, entry->texture);
        }
        item->anim.x = entry->x + column * list->ops->columnWidth(&list->cursor) + list->x;
        item->anim.y = entry->y + row * list->ops->rowHeight(&list->cursor) + list->y;
        item->anim.priority = entry->depth;
        if (entry->init) {
            entry->init(entry, entry->item);
        }
        break;

    case LIST_UPDATE:
        for (i = 0; i < list->count; i++) {
            GuideUpdateListItem(list, i);
        }
        break;

    case LIST_DRAW:
        for (i = 0; i < list->count; i++) {
            GuideDrawListItem(list, i);
        }
        break;

    case LIST_REMOVE:
        first = list->ops->firstRow(&list->cursor);
        for (i = 0; i < list->count; i++) {
            item = &list->items[i];
            if (item->row != -1 && item->row - first == index / list->columns &&
                item->column == index % list->columns) {
                item->row = -1;
            }
        }
        break;
    }
}
