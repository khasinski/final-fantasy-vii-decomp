#ifndef GUIDE_WINDOW_H
#define GUIDE_WINDOW_H

#include "guide.h"

typedef struct GuideListItem GuideListItem;
typedef struct GuideListEntry GuideListEntry;

typedef struct {
    u8 unknown00[74];
    s16 scrollY;
} GuideListCursor;

typedef struct {
    u8 unknown00[40];
    void (*clear)(GuideListCursor*);
    u8 unknown2C[4];
    s32 (*put)(GuideListCursor*, u8*);
    u8 unknown34[4];
    void (*move)(GuideListCursor*, s32, s32);
    s32 (*column)(GuideListCursor*);
    s32 (*row)(GuideListCursor*);
    s32 (*firstRow)(GuideListCursor*);
    void (*setColors)(GuideListCursor*, s32, s32);
    void (*setStyle)(GuideListCursor*, u8);
    u8 (*style)(GuideListCursor*);
    u8 unknown54[12];
    s32 (*columnWidth)(GuideListCursor*);
    s32 (*rowHeight)(GuideListCursor*);
    u8 unknown68[16];
    void (*refresh)(GuideListCursor*);
    s32 (*needsWrap)(GuideListCursor*, u8*);
    s32 (*wrap)(GuideListCursor*);
    void (*layout)(GuideListCursor*, s32, s32, s32);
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
    u8 unknown00[8];
    u32 flags;
    u8 unknown0C[16];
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

void GuideInitListItem(GuideListItem* item, s32* data);

enum {
    LIST_CLEAR = -1,
    LIST_INSERT,
    LIST_UPDATE,
    LIST_DRAW,
    LIST_REMOVE
};

void GuideListCommand(GuideList* list, s32 command, s32 index);

typedef s32 (*GuideOpcode)(GuideWindow*, void*, s32);

typedef struct {
    GuideOpcode opcode;
    s32 nesting;
    void* args;
} GuideLine;

typedef struct {
    GuideList* list;
    GuideLine* script;
    s32 nextLine;
    s32 lineCount;
    s32 flags;
    s16 result, previousResult;
    void* data;
    s16 frame;
    s16 textOffset;
} GuideSavedList;

struct GuideWindow {
    GuideLine* script;
    s16 lineCount;
    s16 unknown06;
    GuideList* list;
    s16 line;
    s16 frame;
    u32 pressed, held;
    s16 halted, textOffset;
    s32 interval;
    u32 skipMask, fastMask;
    s16 length, result;
    s16 previousResult, stackDepth;
    u8 unknown30[4];
    void* data;
    void* buffer;
    GuideSavedList* stack;
    void* workspace;
    void* tail;
    void (*listCommand)(GuideList*, s32, s32);
    u8 storage[256];
    GuideSavedList saved[16];
    u8 scratch[256];
    u8 extra[132];
};

typedef s32 (*GuideArgument)(GuideWindow*);

s32 GuideFindBlockEnd(GuideWindow* window, s32 line);
s32 GuideFindBlockStart(GuideWindow* window, s32 line, GuideOpcode* opcodes, s32 count);
s32 GuideClearWindow(GuideWindow* window, void* args, s32 frame);
void GuideFormat(char* dst, const char* format, ...);
void GuideShowError(GuideWindow* window, char* text);

#endif
