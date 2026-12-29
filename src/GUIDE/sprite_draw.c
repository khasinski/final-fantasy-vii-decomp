//! PSYQ=4.0 G=8 COMM=true O=1 CC1=2.6.3
#include "sprite.h"

// Selects, moves, opens and closes the windows, and draws their panes.

s32 g_SpriteCount;
s32 g_SpriteError;

s32 GuideSelectSprite(s16 sprite) {
    s32 i;

    if (g_SpriteSlots[sprite].flags & SPRITE_ACTIVE) {
        for (i = 0; i < g_SpriteCount; i++) {
            g_SpriteSlots[i].selected = 0;
        }
        g_SpriteSlots[sprite].selected = 1;
    } else {
        return -1;
    }
    return 0;
}

void GuideMoveSprite(s16 sprite, s16 x, s16 y) {
    if (g_SpriteSlots[sprite].flags & SPRITE_ACTIVE) {
        GuidePlaceSprite(sprite, x, y, g_SpriteSlots[sprite].target.w, g_SpriteSlots[sprite].target.h);
    }
}

void GuideResizeSprite(s16 sprite, s16 w, s16 h) {
    if (g_SpriteSlots[sprite].flags & SPRITE_ACTIVE) {
        GuidePlaceSprite(sprite, g_SpriteSlots[sprite].target.x, g_SpriteSlots[sprite].target.y, w, h);
    }
}

s32 GuideSelectedSprite(void) {
    s32 i;

    for (i = 0; i < g_SpriteCount; i++) {
        if (g_SpriteSlots[i].flags & SPRITE_ACTIVE && g_SpriteSlots[i].selected) {
            return i;
        }
    }
    return -1;
}

s32 GuideReadSprite(s16 sprite, SpriteSlot* copy) {
    if (g_SpriteSlots[sprite].flags & SPRITE_ACTIVE) {
        *copy = g_SpriteSlots[sprite];
        return 0;
    }
    return -1;
}

void GuidePlaceSprite(s16 sprite, s16 x, s16 y, s16 w, s16 h) {
    if (!GuideSpriteOpening(sprite) && !GuideSpriteClosing(sprite) && !GuideSpriteRollingUp(sprite) &&
        !GuideSpriteState(sprite)) {
        g_SpriteSlots[sprite].pane.width = w;
        g_SpriteSlots[sprite].pane.height = h;
    }
    g_SpriteSlots[sprite].pane.x = x;
    g_SpriteSlots[sprite].pane.y = y;
    g_SpriteSlots[sprite].target.x = x;
    g_SpriteSlots[sprite].target.y = y;
    g_SpriteSlots[sprite].target.w = w;
    g_SpriteSlots[sprite].target.h = h;
    g_SpriteSlots[sprite].x = x;
    g_SpriteSlots[sprite].y = y;
    g_SpriteSlots[sprite].stepX = w / 16;
    g_SpriteSlots[sprite].stepY = h / 16;
}

void GuideSetSpriteStyle(s16 sprite, s32 style) {
    if (g_SpriteSlots[sprite].flags & SPRITE_ACTIVE) {
        if (style) {
            g_SpriteSlots[sprite].pane.attribute |= SPRITE_TRANSLUCENT;
        } else {
            g_SpriteSlots[sprite].pane.attribute ^= SPRITE_TRANSLUCENT;
        }
    }
}

s32 GuideSpriteOpening(s16 sprite) {
    if (!(g_SpriteSlots[sprite].flags & SPRITE_ACTIVE)) {
        return -1;
    }
    return g_SpriteSlots[sprite].pane.width != g_SpriteSlots[sprite].target.w;
}

s32 GuideSpriteClosing(s16 sprite) {
    s16 flags = g_SpriteSlots[sprite].flags;

    if (flags & SPRITE_ACTIVE) {
        return -1;
    }
    return (flags & SPRITE_CLOSING) > 0;
}

#define RAISE(channel, step)                 \
    if (pane.channel + (step) < 255) {       \
        pane.channel += (step);              \
    } else {                                 \
        pane.channel = 255;                  \
    }

#define LOWER(channel, step)      \
    if (pane.channel > (step)) {  \
        pane.channel -= (step);   \
    } else {                      \
        pane.channel = 0;         \
    }

// Fills the pane with strips of four lines, each a step away from the colour before.
void GuideDrawGradient(SpriteSlot* slot, s32 selected) {
    GuideBorder pane = slot->pane;
    s32 bottom = pane.y + pane.height;
    s32 r = slot->gradient.r;
    s32 g = slot->gradient.g;
    s32 b = slot->gradient.b;

    if (selected || !(slot->highlight.mode & COLOR_SET)) {
        pane.r = slot->base.r;
        pane.g = slot->base.g;
        pane.b = slot->base.b;
    } else {
        pane.r = slot->highlight.r;
        pane.g = slot->highlight.g;
        pane.b = slot->highlight.b;
    }
    pane.height = 4;
    for (;;) {
        if (slot->base.mode & COLOR_RED) {
            RAISE(r, r);
            LOWER(g, g);
            LOWER(b, b);
        } else if (slot->base.mode & COLOR_GREEN) {
            RAISE(g, g);
            LOWER(r, r);
            LOWER(b, b);
        } else if (slot->base.mode & COLOR_BLUE) {
            RAISE(b, b);
            LOWER(r, r);
            LOWER(g, g);
        }
        GuideDrawBorder(&pane, &g_OrderingTables[g_Buffer], slot->depth);
        if (pane.y + 4 >= bottom - 4) {
            break;
        }
        pane.y += 4;
    }
    if (pane.y + 4 < bottom) {
        pane.y += 4;
        pane.height = bottom - pane.y;
        GuideDrawBorder(&pane, &g_OrderingTables[g_Buffer], slot->depth);
    }
}

void GuideSetSpriteGradient(s16 sprite, u8 r, u8 g, u8 b) {
    if (g_SpriteSlots[sprite].flags & SPRITE_ACTIVE) {
        g_SpriteSlots[sprite].gradient.r = r;
        g_SpriteSlots[sprite].gradient.g = g;
        g_SpriteSlots[sprite].gradient.b = b;
    }
}

// A dark line around the pane, and three lines around that which get lighter.
void GuideDrawBevel(SpriteSlot* slot) {
    GuideStroke line;
    s32 i, near, far;

    line.attribute = 0;
    line.r = 1;
    line.g = 1;
    line.b = 1;
    line.x0 = slot->pane.x;
    line.y0 = slot->pane.y - 1;
    line.x1 = slot->pane.x + slot->pane.width;
    line.y1 = slot->pane.y - 1;
    GuideSortLine(&line, &g_OrderingTables[g_Buffer], slot->depth);
    line.x0 = slot->pane.x;
    line.y0 = slot->pane.y + slot->pane.height;
    line.x1 = slot->pane.x + slot->pane.width;
    line.y1 = slot->pane.y + slot->pane.height;
    GuideSortLine(&line, &g_OrderingTables[g_Buffer], slot->depth);
    line.x0 = slot->pane.x;
    line.y0 = slot->pane.y - 1;
    line.x1 = slot->pane.x;
    line.y1 = slot->pane.y + slot->pane.height;
    GuideSortLine(&line, &g_OrderingTables[g_Buffer], slot->depth);
    line.x0 = slot->pane.x + slot->pane.width;
    line.y0 = slot->pane.y - 1;
    line.x1 = slot->pane.x + slot->pane.width;
    line.y1 = slot->pane.y + slot->pane.height;
    GuideSortLine(&line, &g_OrderingTables[g_Buffer], slot->depth);
    for (i = 0; i < 3; i++) {
        if (slot->style & FRAME_BEVEL_COLORED) {
            line.r = slot->frame.r + i * slot->frame.r;
            line.g = slot->frame.g + i * slot->frame.g;
            line.b = slot->frame.b + i * slot->frame.b;
        } else {
            line.r = g_BevelShades[i];
            line.g = g_BevelShades[i];
            line.b = g_BevelShades[i];
        }
        near = i - 3;
        line.x0 = slot->pane.x + near;
        line.y0 = slot->pane.y - i - 2;
        line.x1 = slot->pane.x + slot->pane.width - (far = i - 2);
        line.y1 = slot->pane.y - i - 2;
        GuideSortLine(&line, &g_OrderingTables[g_Buffer], slot->depth);
        line.x0 = slot->pane.x + near;
        line.y0 = slot->pane.y + slot->pane.height + i + 1;
        line.x1 = slot->pane.x + slot->pane.width - near;
        line.y1 = slot->pane.y + slot->pane.height + i + 1;
        GuideSortLine(&line, &g_OrderingTables[g_Buffer], slot->depth);
        line.x0 = slot->pane.x - i - 1;
        line.y0 = slot->pane.y + near;
        line.x1 = slot->pane.x - i - 1;
        line.y1 = slot->pane.y + slot->pane.height - far;
        GuideSortLine(&line, &g_OrderingTables[g_Buffer], slot->depth);
        line.x0 = slot->pane.x + slot->pane.width + i + 1;
        line.y0 = slot->pane.y + near;
        line.x1 = slot->pane.x + slot->pane.width + i + 1;
        line.y1 = slot->pane.y + slot->pane.height - far;
        GuideSortLine(&line, &g_OrderingTables[g_Buffer], slot->depth);
    }
}

void GuideOpenSprite(SpriteSlot* slot) {
    slot->pane.x -= slot->stepX;
    slot->pane.y -= slot->stepY;
    slot->pane.width += slot->stepX * 2;
    slot->pane.height += slot->stepY * 2;
    if (slot->pane.width >= slot->target.w || slot->pane.height >= slot->target.h) {
        slot->pane.x = slot->target.x;
        slot->pane.y = slot->target.y;
        slot->pane.width = slot->target.w;
        slot->pane.height = slot->target.h;
        slot->flags ^= SPRITE_OPENING;
    }
}

void GuideDrawShadedPane(SpriteSlot* slot) {
    POLY_G4 poly;

    SetPolyG4(&poly);
    if (slot->pane.attribute & SPRITE_TRANSLUCENT) {
        SetSemiTrans(&poly, 1);
    } else {
        SetSemiTrans(&poly, 0);
    }
    poly.x0 = slot->pane.x;
    poly.y0 = slot->pane.y;
    poly.x1 = slot->pane.x + slot->pane.width;
    poly.y1 = slot->pane.y;
    poly.x2 = slot->pane.x;
    poly.y2 = slot->pane.y + slot->pane.height;
    poly.x3 = slot->pane.x + slot->pane.width;
    poly.y3 = slot->pane.y + slot->pane.height;
    if (slot->base.mode & COLOR_RED) {
        setRGB0(&poly, 150, 0, 0);
        setRGB1(&poly, 95, 0, 0);
        setRGB2(&poly, 95, 0, 0);
        setRGB3(&poly, 50, 0, 0);
    } else if (slot->base.mode & COLOR_GREEN) {
        setRGB0(&poly, 0, 150, 0);
        setRGB1(&poly, 0, 95, 0);
        setRGB2(&poly, 0, 95, 0);
        setRGB3(&poly, 0, 50, 0);
    } else if (slot->base.mode & COLOR_BLUE) {
        setRGB0(&poly, 0, 0, 150);
        setRGB1(&poly, 0, 0, 95);
        setRGB2(&poly, 0, 0, 95);
        setRGB3(&poly, 0, 0, 50);
    } else {
        setRGB0(&poly, slot->corners[0].r, slot->corners[0].g, slot->corners[0].b);
        setRGB1(&poly, slot->corners[1].r, slot->corners[1].g, slot->corners[1].b);
        setRGB2(&poly, slot->corners[2].r, slot->corners[2].g, slot->corners[2].b);
        setRGB3(&poly, slot->corners[3].r, slot->corners[3].g, slot->corners[3].b);
    }
    GuideSortPrimitive(&poly, &g_OrderingTables[g_Buffer], slot->depth);
}

void GuideDrawPane(SpriteSlot* slot, s32 selected) {
    if (slot->flags & SPRITE_TEXTURED) {
        GuideDrawTexturedPane(slot, selected);
    }
    if (slot->flags & SPRITE_SHADED) {
        GuideDrawShadedPane(slot);
    } else if (slot->flags & SPRITE_GRADIENT) {
        GuideDrawGradient(slot, selected);
    }
    if (slot->flags & 0x7FFF && slot->flags & SPRITE_FLAT) {
        slot->pane.r = slot->base.r;
        slot->pane.g = slot->base.g;
        slot->pane.b = slot->base.b;
        if (slot->highlight.mode) {
            slot->pane.r = slot->highlight.r;
            slot->pane.g = slot->highlight.g;
            slot->pane.b = slot->highlight.b;
        }
        GuideDrawBorder(&slot->pane, &g_OrderingTables[g_Buffer], slot->depth);
    }
}

void GuideSetSpriteTexture(s16 sprite, s16 pageX, s16 pageY, s16 u, s16 v, s16 w, s16 h, s16 clutX, s16 clutY,
                           s16 mode) {
    SpriteSlot* slot = &g_SpriteSlots[sprite];

    slot->page = GetTPage(mode, slot->pane.attribute, pageX, pageY);
    slot->clut = GetClut(clutX, clutY);
    slot->u = u;
    slot->v = v;
    slot->textureWidth = w;
    slot->textureHeight = h;
}

void GuideDrawTexturedPane(SpriteSlot* slot, s32 selected) {
    POLY_FT4 poly;

    SetPolyFT4(&poly);
    if (slot->pane.attribute & SPRITE_TRANSLUCENT) {
        SetSemiTrans(&poly, 1);
    } else {
        SetSemiTrans(&poly, 0);
    }
    if (selected || !(slot->highlight.mode & COLOR_SET)) {
        poly.r0 = slot->texture.r;
        poly.g0 = slot->texture.g;
        poly.b0 = slot->texture.b;
    } else {
        poly.r0 = slot->texture.r / 2;
        poly.g0 = slot->texture.g / 2;
        poly.b0 = slot->texture.b / 2;
    }
    poly.x0 = slot->pane.x;
    poly.y0 = slot->pane.y;
    poly.x1 = slot->pane.x + slot->pane.width;
    poly.y1 = slot->pane.y;
    poly.x2 = slot->pane.x;
    poly.y2 = slot->pane.y + slot->pane.height;
    poly.x3 = slot->pane.x + slot->pane.width;
    poly.y3 = slot->pane.y + slot->pane.height;
    poly.u0 = slot->u;
    poly.v0 = slot->v;
    poly.u1 = slot->u + slot->textureWidth;
    poly.v1 = slot->v;
    poly.u2 = slot->u;
    poly.v2 = slot->v + slot->textureHeight;
    poly.u3 = slot->u + slot->textureWidth;
    poly.v3 = slot->v + slot->textureHeight;
    poly.tpage = slot->page;
    poly.clut = slot->clut;
    GuideSortPrimitive(&poly, &g_OrderingTables[g_Buffer], slot->depth);
}

void GuideSetSpriteTextureColor(s16 sprite, u8 r, u8 g, u8 b) {
    g_SpriteSlots[sprite].texture.mode = COLOR_SET;
    g_SpriteSlots[sprite].texture.r = r;
    g_SpriteSlots[sprite].texture.g = g;
    g_SpriteSlots[sprite].texture.b = b;
}

s32 GuideCloseSprite(SpriteSlot* slot) {
    if ((s16)slot->pane.width < 8 || (s16)slot->pane.height < 16) {
        slot->flags ^= SPRITE_CLOSING;
        GuideFreeSprite(slot->id);
        return 0;
    }
    slot->pane.x += slot->stepX;
    slot->pane.y += slot->stepY;
    slot->pane.width -= slot->stepX * 2;
    slot->pane.height -= slot->stepY * 2;
    return 1;
}

s32 GuideRollUpSprite(SpriteSlot* slot) {
    s16 height = slot->pane.height;

    if (height < 16) {
        slot->flags ^= SPRITE_ROLLING_UP;
        GuideFreeSprite(slot->id);
        return 0;
    }
    slot->pane.height = height - slot->stepY * 2;
    return 1;
}

void GuideUnrollSprite(SpriteSlot* slot) {
    if ((slot->pane.height += slot->stepY * 2) >= slot->target.h) {
        slot->pane.height = slot->target.h;
        slot->flags ^= SPRITE_UNROLLING;
    }
}

// Moves an opening or closing window on, and tells if there is something to draw.
s32 GuideStepSprite(SpriteSlot* slot) {
    s32 visible = 1;

    if (!(slot->state & SPRITE_VISIBLE)) {
        return 0;
    }
    if (slot->flags & SPRITE_ACTIVE) {
        if (slot->flags & SPRITE_OPENING) {
            GuideOpenSprite(slot);
        } else if (slot->flags & SPRITE_UNROLLING) {
            GuideUnrollSprite(slot);
        }
    } else if (slot->flags & SPRITE_CLOSING) {
        visible = GuideCloseSprite(slot);
    } else if (slot->flags & SPRITE_ROLLING_UP) {
        visible = GuideRollUpSprite(slot);
    }
    return visible;
}

s32 GuideSpriteRollingUp(s16 sprite) {
    s16 flags = g_SpriteSlots[sprite].flags;

    if (flags & SPRITE_ACTIVE) {
        return -1;
    }
    return (flags & SPRITE_ROLLING_UP) > 0;
}

s32 GuideSpriteState(s16 sprite) {
    s16 flags = g_SpriteSlots[sprite].flags;

    if (!(flags & SPRITE_ACTIVE)) {
        return -1;
    }
    return (flags & SPRITE_UNROLLING) > 0;
}

void GuideSetSpriteCorner(s16 sprite, s32 corner, s32 r, s32 g, s32 b) {
    g_SpriteSlots[sprite].corners[corner].r = r;
    g_SpriteSlots[sprite].corners[corner].g = g;
    g_SpriteSlots[sprite].corners[corner].b = b;
}

s32 GuideSpriteError(void) { return g_SpriteError; }

// Lines around the pane, and a translucent shadow below and to the right of it.
void GuideDrawShadow(SpriteSlot* slot) {
    GuideStroke bottom, right, corner;
    s32 i;

    GuideDrawLines(slot);
    bottom.attribute = SPRITE_TRANSLUCENT;
    right.attribute = SPRITE_TRANSLUCENT;
    corner.attribute = SPRITE_TRANSLUCENT;
    bottom.r = slot->pane.r / 4;
    bottom.g = slot->pane.g / 4;
    bottom.b = slot->pane.b / 4;
    right.r = slot->pane.r / 4;
    right.g = slot->pane.g / 4;
    right.b = slot->pane.b / 4;
    corner.r = slot->pane.r / 4;
    corner.g = slot->pane.g / 4;
    corner.b = slot->pane.b / 4;
    bottom.x0 = slot->pane.x + 10;
    bottom.y0 = slot->pane.y + slot->pane.height + 1;
    bottom.x1 = bottom.x0 + slot->pane.width - 10;
    bottom.y1 = slot->pane.y + slot->pane.height + 1;
    right.x0 = slot->pane.x + slot->pane.width + 1;
    right.y0 = slot->pane.y + 2;
    right.x1 = slot->pane.x + slot->pane.width + 1;
    right.y1 = right.y0 + slot->pane.height + 3;
    corner.x0 = slot->pane.x + 9;
    corner.y0 = slot->pane.y + slot->pane.height;
    corner.x1 = corner.x0;
    corner.y1 = corner.y0 + 5;
    for (i = 0; i < 7; i++) {
        if (i < 5) {
            GuideSortLine(&bottom, &g_OrderingTables[g_Buffer], slot->depth);
            bottom.y0++;
            bottom.y1++;
        } else {
            right.y0++;
            right.y1--;
            corner.y1--;
        }
        GuideSortLine(&corner, &g_OrderingTables[g_Buffer], slot->depth);
        corner.x0--;
        corner.x1--;
        GuideSortLine(&right, &g_OrderingTables[g_Buffer], slot->depth);
        right.x0++;
        right.x1++;
    }
}
