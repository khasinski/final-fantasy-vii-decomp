#ifndef GUIDE_WIPE_H
#define GUIDE_WIPE_H

#include "window.h"
#include <libgte.h>

// Each page occupies 512 x 240 pixels in VRAM. A 2D wipe uses two 256-pixel sprites per page.

#define ONE 4096 // the scale 1

enum { WIPE_NONE = -1 };

// The zoom wipe goes from one rectangle to the other.
typedef struct {
    RECT screen;
    RECT thumbnail;
} ZoomRects;

typedef struct WipeTile WipeTile;

extern WipeTile* g_Wipe3D;
extern s16 g_WipeAngleX, g_WipeAngleY, g_WipeAngleZ;
extern VECTOR g_WipeTranslation;
extern s16 g_WipeKind;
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
void GuideResetWipeView(void);
void GuideSetWipeQuad(SVECTOR* v, s32 left, s32 top, s32 right, s32 bottom);
void GuideBeginZoom(ZoomRects* rects);
void GuideInitWipe2D(void);
void GuideDrawWipe2D(s32 page, u16 depth);
void GuideFreeWipes(void);

#endif
