#ifndef GUIDE_WINDOW_H
#define GUIDE_WINDOW_H

#include "anim.h"
#include "glyph.h"

typedef struct GuideListItem GuideListItem;

typedef struct {
    s16 originX, originY;
    s16 penX, penY;
    s16 penClutX, penClutY;
    s16 x, y;
    s16 textureX, textureY;
    s16 clutX, clutY;
    s16 columns, rows;
    s16 topRow, firstRow;
    s16 column, lastRow;
    s16 foreground, background;
    s16 savedForeground, savedBackground;
    u8 style;
    u8 unknown2D;
    s16 glyphX, glyphY;
    u8 unknown32[2];
    u16* palette;
    u8* characters;
    u8* colors;
    u8* styles;
    u8* offsets;
    s16 scrollStep, scrollY;
    s16 scrollDelay, scrollTimer;
    s16 scrollCount;
    s16 depth;
    struct GuideListOps* ops;
} GuideListCursor;

typedef struct GuideListOps {
    s16 cellWidth, cellHeight;
    s16 glyphWidth, glyphHeight;
    u8 unknown08[4];
    void (*init)(GuideListCursor*, struct GuideListOps*);
    u8 unknown10[4];
    void (*setTexture)(GuideListCursor*, s32, s32, s32, s32);
    void (*grid)(GuideListCursor*, s32, s32, s32, s32, s32);
    void (*configure)(GuideListCursor*, u32, u8*);
    void (*resetPen)(GuideListCursor*);
    void (*print)(GuideListCursor*, u8*, s32, s32, s32);
    void (*clear)(GuideListCursor*);
    void (*scroll)(GuideListCursor*);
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

// Called without a prototype: (x, y, ink, paper, u16 height, u16 width, spaceX, spaceY, text)
s32 GuideDrawText();
void GuideScrollTextGrid(GuideListCursor* grid);
s32 GuidePutGridCharacter(GuideListCursor* grid, u8* text);

struct GuideListEntry {
    s16 index;
    s16 selection;
    s16 depth;
    u8 unknown06[6];
    s16 texture;
    s16 x, y;
    s16 clutX, clutY;
    s16 unknown16;
    void (*init)(GuideListEntry*, GuideAnim*);
    void (*update)(GuideListEntry*, GuideAnim*);
    void (*draw)(GuideListEntry*, GuideAnim*);
    s32* data;
    GuideAnim* item;
    s16 ready;
    u8 unknown2E[2];
};

struct GuideListItem {
    GuideAnim anim;
    GuideListEntry* entry;
    s32 row;
    s32 column;
};

enum { SCRIPT_CLOSE = -3, SCRIPT_HALT, SCRIPT_JUMP, SCRIPT_NEXT, SCRIPT_WAIT };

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

typedef struct {
    s32 attribute; // as in GuideBorder
    s16 x0, y0, x1, y1;
    u8 r, g, b;
} GuideStroke;

void GuideDrawBorder(GuideBorder* border, GsOT* table, u16 depth);
void GuideSortLine(GuideStroke* line, GsOT* table, u16 depth);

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
    s16 textureX, textureY, clutX, clutY;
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
    u8* cellData;
    GuideListEntry* entries;
    GuideListItem* items;
    s16 count;
    u8 unknown6A[2];
    GuideListCursor cursor;
};

enum { LIST_CLEAR = -1, LIST_INSERT, LIST_UPDATE, LIST_DRAW, LIST_REMOVE };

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

// A line of a menu
typedef struct GuideChoice GuideChoice;
struct GuideChoice {
    char* label;
    char* inactive;
    s32 column, row;
    s32 flags;
    GuideList* child;
    s32 (*focus)(GuideList*, GuideChoice*, s32, s32);
    s32 (*accept)(GuideList*, GuideChoice*, s32);
};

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
void GuideRefreshWindow(GuideWindow* window);
void GuideUpdateWindow(GuideWindow* window);
s32 GuideWindowResult(GuideWindow* window);

#endif
