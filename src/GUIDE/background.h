#ifndef GUIDE_BACKGROUND_H
#define GUIDE_BACKGROUND_H

#include "display.h"

// libgs: a background made of cells
typedef struct {
    u8 u, v;
    u16 clut;
    u16 flag;
    u16 tpage;
} GsCELL;

typedef struct {
    u8 cellw, cellh;
    u16 ncellw, ncellh;
    GsCELL* base;
    u16* index;
} GsMAP;

typedef struct {
    u32 attribute;
    s16 x, y;
    s16 w, h;
    s16 scrollx, scrolly;
    u8 r, g, b;
    GsMAP* map;
    s16 mx, my;
    s16 scalex, scaley;
    s32 rotate;
} GsBG;

void GuideInitMapBackground(void);
void GsSortBg(GsBG* bg, GsOT* table, u16 depth);

#endif
