#ifndef GUIDE_WIPE_H
#define GUIDE_WIPE_H

#include "window.h"
#include <libgte.h>

// The wipes between two pages. The old page and the new one are pictures of 512 x 240 pixels in VRAM, side by side
// behind each other: every wipe draws them as sprites of 256 pixels, two for each page.

#define ONE 4096 // the scale 1

enum { WIPE_NONE = -1 };

extern s16 g_WipeState; // WIPE_NONE without the memory for the sprites
extern GuideSprite* g_Wipe2D;
extern s16 g_WipeTime;     // frames since the start
extern s16 g_WipeOpenTime; // frames of the second half, -1 in the first one
extern s16 g_WipeLength;

// The zoom goes from the whole screen into a rectangle of it.
extern RECT g_ZoomRect;
extern s16 g_ZoomX, g_ZoomY, g_ZoomWidth, g_ZoomHeight;

void* malloc(u32 size);
void free(void* memory);
void GuideInitWipe2D(void);
void GuideDrawWipe2D(s32 page, u16 depth);
void GuideFreeWipes(void);
void GuideDrawBorder(GuideBorder* border, GsOT* table, u16 depth);

#endif
