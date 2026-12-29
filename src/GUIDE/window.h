#ifndef GUIDE_WINDOW_H
#define GUIDE_WINDOW_H

#include "guide.h"

typedef struct GuideListItem GuideListItem;

typedef struct {
    u8 unknown00[74];
    s16 scrollY;
} GuideListCursor;

typedef struct GuideListOps {
    u8 unknown00[12];
    void (*init)(GuideListCursor*, struct GuideListOps*);
    u8 unknown10[4];
    void (*bounds)(GuideListCursor*, s32, s32, s32, s32);
    void (*grid)(GuideListCursor*, s32, s32, s32, s32, s32);
    void (*configure)(GuideListCursor*, u32, s32);
    u8 unknown20[8];
    void (*clear)(GuideListCursor*);
    u8 unknown2C[4];
    s32 (*put)(GuideListCursor*, u8*);
    void (*draw)(GuideListCursor*);
    void (*move)(GuideListCursor*, s32, s32);
    s32 (*column)(GuideListCursor*);
    s32 (*row)(GuideListCursor*);
    s32 (*firstRow)(GuideListCursor*);
    void (*setColors)(GuideListCursor*, s32, s32);
    void (*setStyle)(GuideListCursor*, u8);
    u8 (*style)(GuideListCursor*);
    u8 unknown54[4];
    void (*beginChoices)(GuideListCursor*);
    void (*endChoices)(GuideListCursor*);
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
    s16 ready;
    u8 unknown2E[2];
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

enum {
    SCRIPT_CLOSE = -3,
    SCRIPT_HALT,
    SCRIPT_JUMP,
    SCRIPT_NEXT,
    SCRIPT_WAIT
};

typedef s32 (*GuideOpcode)(GuideWindow*, void*, s32);

typedef struct {
    GuideOpcode opcode;
    s32 nesting;
    void* args;
} GuideLine;

typedef struct {
    GuideLine* script;
    s32 interval;
    u32 skipMask, fastMask;
    s32 spacing;
} GuideScript;

typedef struct {
    void (*init)(GuideWindow*, GuideScript*);
    void (*update)(GuideWindow*, GuideScript*);
} GuideListCallbacks;

typedef struct {
    s32 attribute; // negative to hide, bit 30: translucent, bits 28-29: blend mode
    s16 x, y;
    u16 width, height;
    u8 r, g, b;
} GuideBorder;

typedef struct GuideList GuideList;
struct GuideList {
    GuideListCallbacks* callbacks;
    GuideScript* config;
    u32 flags;
    void (*open)(GuideWindow*, GuideList*);
    void (*update)(GuideWindow*, GuideList*);
    void (*draw)(GuideWindow*, GuideList*);
    void (*sound)(GuideWindow*, s32);
    GuideListOps* ops;
    s16 x, y;
    s16 columns, rows;
    s16 left, top, right, bottom;
    s16 depth;
    s16 unknown32;
    GuideBorder border;
    s16 foreground, background;
    u8 style;
    u8 unknown49;
    s16 selectedFg, selectedBg;
    u8 selectedStyle;
    u8 unknown4F;
    s16 inactiveFg, inactiveBg;
    u8 inactiveStyle;
    u8 unknown55[7];
    s32 options;
    GuideListEntry* entries;
    GuideListItem* items;
    s16 count;
    u8 unknown6A[2];
    GuideListCursor cursor;
};

void GuideInitListItem(GuideListItem* item, s32* data);

enum {
    LIST_CLEAR = -1,
    LIST_INSERT,
    LIST_UPDATE,
    LIST_DRAW,
    LIST_REMOVE
};

void GuideListCommand(GuideList* list, s32 command, s32 index);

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
void GuideOpenList(GuideWindow* window, GuideList* list);
void GuidePushWindow(GuideWindow* window, s32 flags);
void GuidePopWindow(GuideWindow* window);
void GuideScriptNoOp(GuideWindow* window, s32 sound);
int sprintf(char* dst, const char* format, ...);
void GuidePrintLabel(GuideWindow* window, char* text);

void GuideCloseWindow(GuideWindow* window);
void GuideOpenWindow(GuideWindow* window, GuideList* list);
void GuideResetWindow(GuideWindow* window);
void GuideUpdateWindow(GuideWindow* window);
s32 GuideWindowResult(GuideWindow* window);

#endif
