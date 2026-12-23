#ifndef RETAIL_SNOW_MENU_H
#define RETAIL_SNOW_MENU_H

#include <common.h>
#include <libgte.h>
#include <libgpu.h>

// Primitives written a word at a time.
typedef struct {
    /* 0x00 */ u32 tag;
    /* 0x04 */ u32 colorCode;
    /* 0x08 */ u32 xy;
    /* 0x0C */ u32 uvClut;
    /* 0x10 */ u32 wh;
} SnowSprite;

typedef struct {
    /* 0x00 */ u32 tag;
    /* 0x04 */ u32 colorCode;
    /* 0x08 */ u32 xy;
    /* 0x0C */ u32 wh;
} SnowRect;

typedef struct {
    /* 0x00 */ u32 tag;
    /* 0x04 */ u32 mode;
} SnowDrawMode;

typedef struct {
    /* 0x00 */ u32 tag;
    /* 0x04 */ u32 modes[2];
} SnowTextMode;

typedef struct {
    /* 0x00 */ u32 tag;
    /* 0x04 */ u32 colorCode;
    /* 0x08 */ u32 xy[4];
    /* 0x18 */ u32 end;
} SnowOutline;

typedef struct {
    /* 0x00 */ u32 tag;
    /* 0x04 */ u32 colorCode;
    /* 0x08 */ u32 xy;
} SnowDot;

typedef struct {
    /* 0x00 */ u32 uvClut;
    /* 0x04 */ s32 wh;
} SnowGlyph;

typedef struct {
    /* 0x00 */ u32 xy;
    /* 0x04 */ u32 uvClut;
    /* 0x08 */ u32 wh;
    /* 0x0C */ u32 mode;
} SnowPicture;

typedef struct {
    /* 0x00 */ s16 x;
    /* 0x02 */ s16 y;
    /* 0x04 */ s16 count;
    /* 0x06 */ s16 width;
    /* 0x08 */ s16 pulse;
    /* 0x0C */ u8** items;
} SnowMenu;

// Work area in the scratchpad.
typedef struct {
    /* 0x00 */ s32 value; // the color of the frame, or the number of lines
    /* 0x04 */ s32 color;
    /* 0x08 */ u8 pad08[0x78];
    /* 0x80 */ s16 x;
    /* 0x82 */ s16 y;
    /* 0x84 */ s16 width;
    /* 0x86 */ s16 height;
    /* 0x88 */ DVECTOR points[4];
} SnowPanel;

#define SNOW_SET_TAG(prim, words) (*(u32*)(prim) = (words) << 24)
#define SNOW_PANEL ((SnowPanel*)0x1F800000)
#define SNOW_TEXT_COLOR 0x787878
#define SNOW_LINES 5
#define SNOW_TOTAL_LINE 3
#define SNOW_BEST_LINE 4
#define SNOW_GREY(level) ((level) | (((level) << 16) | ((level) << 8)))
#define SNOW_PAIR(x, y) (((y) << 16) | (u16)(x))

extern u8* g_SnoboPrimPtr;
extern u_long* g_SnoboOt;
extern s16 g_SnowFrameCounter;
extern s16 g_Snow2CourseIdx;
extern u32 g_SnowBestTimes[];
extern u8 g_SnowBestScores[];
extern u32 g_SnowRecords[][SNOW_LINES];
extern s16 g_SnowScore[];
extern SnowTextMode g_SnowTextMode;

void SnowDrawPanel(SnowPanel* panel, s32 scale, u_long* ot);

#endif
