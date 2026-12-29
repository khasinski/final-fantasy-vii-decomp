#ifndef GUIDE_SPRITE_H
#define GUIDE_SPRITE_H

#include "monster.h"
#include "display.h"

// The window system: panes with a border and a background that open and close in steps.

typedef struct {
    u8 mode, r, g, b;
} SpriteColor;

typedef struct {
    s16 id;
    u16 depth;
    s16 selected;
    u16 state;
    s16 flags;
    s16 style;
    GuideBorder pane;
    GuideStroke frame;
    SpriteColor base, secondary, highlight, secondaryHighlight;
    SpriteColor gradient; // the change of the colour every four lines
    SpriteColor texture;
    SpriteColor corners[4];
    RECT target;
    s16 x, y, stepX, stepY;
    u16 page, clut;
    s16 u, v, textureWidth, textureHeight;
    u8 unknown70[20];
} SpriteSlot;

enum {
    SPRITE_OPENING = 1,
    SPRITE_CLOSING = 2,
    SPRITE_GRADIENT = 8,
    SPRITE_SHADED = 0x10,
    SPRITE_TEXTURED = 0x20,
    SPRITE_FLAT = 0x40,
    SPRITE_ROLLING_UP = 0x80,
    SPRITE_UNROLLING = 0x100,
    SPRITE_KEEP = 0x482,
    SPRITE_ACTIVE = 0x8000
};

// The mode of a colour
enum { COLOR_SET = 1, COLOR_RED = 2, COLOR_GREEN = 4, COLOR_BLUE = 8 };

enum { SPRITE_VISIBLE = 2 };

enum { FRAME_LINES, FRAME_BEVEL, FRAME_BEVEL_COLORED, FRAME_SHADOW = 4, FRAME_NONE = 8, FRAME_HIDDEN = 0x7000 };

#define SPRITE_TRANSLUCENT 0x40000000

extern SpriteSlot g_SpriteSlots[];
extern char g_WindowSystemName[];
extern u8 g_BevelShades[3];

extern s32 g_SpriteCount;
extern s32 g_SpriteError;

s32 strcmp(const char* a, const char* b);
void GuideDrawBorder(GuideBorder* border, GsOT* table, u16 depth);
void GuideSortPrimitive(void* primitive, GsOT* table, u16 depth);
u8* GuideLinkPacket(void* packet, GsOT* table, u16 depth, s32 length);

void GuideDrawPane(SpriteSlot* slot, s32 selected);
void GuideDrawSpriteFrame(SpriteSlot* slot);
void GuideDrawLines(SpriteSlot* slot);
void GuideDrawBevel(SpriteSlot* slot);
void GuideDrawShadow(SpriteSlot* slot);
void GuideDrawTexturedPane(SpriteSlot* slot, s32 selected);
s32 GuideStepSprite(SpriteSlot* slot);
void GuidePlaceSprite(s16 sprite, s16 x, s16 y, s16 w, s16 h);
s32 GuideSpriteOpening(s16 sprite);
s32 GuideSpriteClosing(s16 sprite);
s32 GuideSpriteRollingUp(s16 sprite);
void GuideSortLine(GuideStroke* line, GsOT* table, u16 depth);

#endif
