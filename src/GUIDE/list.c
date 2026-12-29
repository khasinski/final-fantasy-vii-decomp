//! CC1=2.6.3 ASPSX=2.05 G=8 COMM=true O=1
#include "guide.h"

typedef struct GuideListItem GuideListItem;
typedef struct GuideListEntry GuideListEntry;

typedef struct {
    u8 unknown00[74];
    s16 scrollY;
} GuideListCursor;

typedef struct {
    u8 unknown00[60];
    s32 (*column)(GuideListCursor*);
    s32 (*row)(GuideListCursor*);
    s32 (*firstRow)(GuideListCursor*);
    u8 unknown48[24];
    s32 (*columnWidth)(GuideListCursor*);
    s32 (*rowHeight)(GuideListCursor*);
} GuideListOps;

struct GuideListEntry {
    s16 index;
    s16 unknown02;
    s16 depth;
    u8 unknown06[6];
    s16 frame;
    s16 x, y;
    s16 width, height;
    s16 unknown16;
    void (*init)(GuideListEntry*, GuideListItem*);
    void (*update)(GuideListEntry*, GuideListItem*);
    void (*draw)(GuideListEntry*, GuideListItem*);
    s32* data;
    GuideListItem* item;
    u8 unknown2C[4];
};

struct GuideListItem {
    u8 unknown00[216];
    s16 depth;
    s16 x, y;
    u8 unknownDE[18];
    void (*draw)(GuideListItem*);
    u8 unknownF4[8];
    void (*update)(GuideListItem*, s32);
    u8 unknown100[4];
    void (*setSize)(GuideListItem*, s32, s32);
    void (*setFrame)(GuideListItem*, s32);
    u8 unknown10C[4];
    GuideListEntry* entry;
    s32 row;
    s32 column;
};

typedef struct {
    u8 unknown00[28];
    GuideListOps* ops;
    s16 x, y;
    s16 columns, rows;
    u8 unknown28[56];
    GuideListEntry* entries;
    GuideListItem* items;
    s16 count;
    u8 unknown6A[2];
    GuideListCursor cursor;
} GuideList;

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
    item->x = item->entry->x + list->ops->columnWidth(&list->cursor) * item->column + list->x;
    item->y = item->entry->y + (item->row - first) * list->ops->rowHeight(&list->cursor) + list->y -
              list->cursor.scrollY;
    if (item->entry->update) {
        item->entry->update(item->entry, item);
    } else {
        item->update(item, 1);
    }
}

void GuideDrawListItem(GuideList* list, s32 index) {
    GuideListItem* item = &list->items[index];

    if (item->row != -1) {
        if (item->entry->draw) {
            item->entry->draw(item->entry, item);
        } else {
            item->draw(item);
        }
    }
}

void GuideInitListItem(GuideListItem* item, s32* data);

enum {
    LIST_CLEAR = -1,
    LIST_INSERT,
    LIST_UPDATE,
    LIST_DRAW,
    LIST_REMOVE
};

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
        GuideInitListItem(item, entry->data + entry->data[entry->index * 2] / 4);
        entry->item = item;
        if (entry->width != -1) {
            item->setSize(item, entry->width, entry->height);
        }
        if (entry->frame != -1) {
            item->setFrame(item, entry->frame);
        }
        item->x = entry->x + column * list->ops->columnWidth(&list->cursor) + list->x;
        item->y = entry->y + row * list->ops->rowHeight(&list->cursor) + list->y;
        item->depth = entry->depth;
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
