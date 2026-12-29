//! PSYQ=4.0 G=8 COMM=true O=1 CC1=2.6.3
#include "sprite.h"

s32 g_SpriteCount;
s32 g_SpriteError;

void GuideInitSprites(s32 count) {
    s32 i;

    g_SpriteError = 0;
    g_SpriteCount = count;
    for (i = 0; i < g_SpriteCount; i++) {
        memset(&g_SpriteSlots[i], 0, sizeof(SpriteSlot));
    }
    strcpy(g_WindowSystemName, "WinSystem");
    printf("WINDOW SYSTEM INIT OK! WINDOW ALL = %d\nWINDOW SYSTEM Ver 1.03a H.Mizukami\n", g_SpriteCount);
}

s32 GuideCreateSprite(GuideSpriteSpec* spec) {
    s32 i, j;

    if (strcmp(g_WindowSystemName, "WinSystem")) {
        printf("WinSysInit Not Call Exit %s\n", g_WindowSystemName);
        g_SpriteError = -1;
        return g_SpriteError;
    }
    for (i = 0; i < g_SpriteCount; i++) {
        if (!(g_SpriteSlots[i].flags & SPRITE_ACTIVE) && !(g_SpriteSlots[i].state & SPRITE_VISIBLE)) {
            break;
        }
    }
    if (i >= g_SpriteCount) {
        printf("WINDOW OPEN ERLLGAR\n");
        g_SpriteError = -2;
        return g_SpriteError;
    }
    printf("WINDOW OPEN OK WINDOW ID = %d\n", i);
    for (j = 0; j < g_SpriteCount; j++) {
        g_SpriteSlots[j].selected = 0;
    }
    memcpy(&g_SpriteSlots[i], spec, sizeof(SpriteSlot));
    g_SpriteSlots[i].flags |= SPRITE_ACTIVE;
    g_SpriteSlots[i].state |= SPRITE_VISIBLE;
    g_SpriteSlots[i].selected = 1;
    g_SpriteSlots[i].id = i;
    g_SpriteSlots[i].gradient.r = 16;
    g_SpriteSlots[i].gradient.g = 16;
    g_SpriteSlots[i].gradient.b = 16;
    g_SpriteSlots[i].target.x = g_SpriteSlots[i].pane.x - 256;
    g_SpriteSlots[i].target.y = g_SpriteSlots[i].pane.y - 120;
    g_SpriteSlots[i].target.w = g_SpriteSlots[i].pane.width;
    g_SpriteSlots[i].target.h = g_SpriteSlots[i].pane.height;
    g_SpriteSlots[i].x = g_SpriteSlots[i].pane.x - 256;
    g_SpriteSlots[i].y = g_SpriteSlots[i].pane.y - 120;
    g_SpriteSlots[i].stepX = g_SpriteSlots[i].pane.width / 16;
    g_SpriteSlots[i].stepY = g_SpriteSlots[i].pane.height / 16;
    if (g_SpriteSlots[i].flags & SPRITE_OPENING) {
        // The original uses half the width for both axes, even for a non-square pane.
        g_SpriteSlots[i].pane.x = g_SpriteSlots[i].pane.x - 256 + g_SpriteSlots[i].pane.width / 2;
        g_SpriteSlots[i].pane.y = g_SpriteSlots[i].pane.y - 120 + g_SpriteSlots[i].pane.width / 2;
        g_SpriteSlots[i].pane.width = 0;
        g_SpriteSlots[i].pane.height = 0;
    } else if (g_SpriteSlots[i].flags & SPRITE_UNROLLING) {
        g_SpriteSlots[i].pane.height = 0;
    }
    return i;
}

void GuideFreeSprite(s16 sprite) {
    s32 i;
    u16 selected;

    g_SpriteSlots[sprite].flags &= ~SPRITE_ACTIVE;
    if (!(g_SpriteSlots[sprite].flags & SPRITE_KEEP)) {
        selected = g_SpriteSlots[sprite].selected;
        memset(&g_SpriteSlots[sprite], 0, sizeof(SpriteSlot));
        if (selected) {
            for (i = g_SpriteCount - 1; i >= 0; i--) {
                if (g_SpriteSlots[i].flags & SPRITE_ACTIVE) {
                    g_SpriteSlots[i].selected = 1;
                    break;
                }
            }
        }
    }
}

void GuideFreeAllSprites(void) {
    s32 i;
    for (i = 0; i < g_SpriteCount; i++) {
        g_SpriteSlots[i].flags &= ~SPRITE_ACTIVE;
        if (!(g_SpriteSlots[i].flags & SPRITE_KEEP)) {
            memset(&g_SpriteSlots[i], 0, sizeof(SpriteSlot));
        }
    }
}

void GuideHideSprite(s16 sprite) { g_SpriteSlots[sprite].state &= ~SPRITE_VISIBLE; }

void GuideShowSprite(s16 sprite) { g_SpriteSlots[sprite].state |= SPRITE_VISIBLE; }

void GuideSetSpriteRect(s16 sprite, s16 x, s16 y, s16 w, s16 h) {
    g_SpriteSlots[sprite].pane.x = x - 256;
    g_SpriteSlots[sprite].pane.y = y - 120;
    g_SpriteSlots[sprite].pane.width = w;
    g_SpriteSlots[sprite].pane.height = h;
    if (g_SpriteSlots[sprite].flags & SPRITE_OPENING) {
        g_SpriteSlots[sprite].pane.x = x - 256 + w / 2;
        g_SpriteSlots[sprite].pane.y = y - 120 + h / 2;
        g_SpriteSlots[sprite].pane.width = 0;
        g_SpriteSlots[sprite].pane.height = 0;
    } else if (g_SpriteSlots[sprite].flags & SPRITE_UNROLLING) {
        g_SpriteSlots[sprite].pane.height = 0;
    }
    g_SpriteSlots[sprite].target.x = x - 256;
    g_SpriteSlots[sprite].target.y = y - 120;
    g_SpriteSlots[sprite].target.w = w;
    g_SpriteSlots[sprite].target.h = h;
    g_SpriteSlots[sprite].x = x - 256;
    g_SpriteSlots[sprite].y = y - 120;
    g_SpriteSlots[sprite].stepX = w / 16;
    g_SpriteSlots[sprite].stepY = h / 16;
}

void GuideSetSpriteColor(s16 sprite, u8 r, u8 g, u8 b, u16 mode) {
    g_SpriteSlots[sprite].pane.r = r;
    g_SpriteSlots[sprite].pane.g = g;
    g_SpriteSlots[sprite].pane.b = b;
    g_SpriteSlots[sprite].base.mode = COLOR_SET;
    g_SpriteSlots[sprite].base.r = r;
    g_SpriteSlots[sprite].base.g = g;
    g_SpriteSlots[sprite].base.b = b;
    g_SpriteSlots[sprite].base.mode |= mode;
}

void GuideSetSpriteHighlight(s16 sprite, u8 r, u8 g, u8 b) {
    g_SpriteSlots[sprite].highlight.mode = COLOR_SET;
    g_SpriteSlots[sprite].highlight.r = r;
    g_SpriteSlots[sprite].highlight.g = g;
    g_SpriteSlots[sprite].highlight.b = b;
}

void GuideClearSpriteHighlight(s16 sprite) { g_SpriteSlots[sprite].highlight.mode = 0; }

void GuideSetSpriteSecondaryColor(s16 sprite, u8 r, u8 g, u8 b) {
    g_SpriteSlots[sprite].frame.r = r;
    g_SpriteSlots[sprite].frame.g = g;
    g_SpriteSlots[sprite].frame.b = b;
    g_SpriteSlots[sprite].secondary.mode = COLOR_SET;
    g_SpriteSlots[sprite].secondary.r = r;
    g_SpriteSlots[sprite].secondary.g = g;
    g_SpriteSlots[sprite].secondary.b = b;
}

void GuideSetSpriteSecondaryHighlight(s16 sprite, u8 r, u8 g, u8 b) {
    g_SpriteSlots[sprite].secondaryHighlight.mode = COLOR_SET;
    g_SpriteSlots[sprite].secondaryHighlight.r = r;
    g_SpriteSlots[sprite].secondaryHighlight.g = g;
    g_SpriteSlots[sprite].secondaryHighlight.b = b;
}

void GuideClearSpriteSecondaryHighlight(s16 sprite) { g_SpriteSlots[sprite].secondaryHighlight.mode = 0; }

void GuideDrawSprites(void) {
    s32 i;

    for (i = g_SpriteCount - 1; i >= 0; i--) {
        if (GuideStepSprite(&g_SpriteSlots[i])) {
            GuideDrawPane(&g_SpriteSlots[i], g_SpriteSlots[i].selected);
            GuideDrawSpriteFrame(&g_SpriteSlots[i]);
        }
    }
}

void GuideDrawSpriteFrame(SpriteSlot* slot) {
    switch (slot->style) {
    case FRAME_BEVEL:
    case FRAME_BEVEL_COLORED:
        GuideDrawBevel(slot);
        break;
    case FRAME_SHADOW:
        GuideDrawShadow(slot);
        break;
    case FRAME_NONE:
    case FRAME_HIDDEN:
        break;
    default:
        printf("WinLineDraw flag Erroe\n");
    case FRAME_LINES:
        GuideDrawLines(slot);
        break;
    }
}

// Two lines around the pane.
void GuideDrawLines(SpriteSlot* slot) {
    GuideStroke line;
    s32 i;

    line.attribute = slot->frame.attribute;
    line.r = slot->secondary.r;
    line.g = slot->secondary.g;
    line.b = slot->secondary.b;
    if (slot->secondaryHighlight.mode && !slot->selected) {
        line.r = slot->secondaryHighlight.r;
        line.g = slot->secondaryHighlight.g;
        line.b = slot->secondaryHighlight.b;
    }
    for (i = 0; i < 2; i++) {
        line.x0 = slot->pane.x;
        line.y0 = slot->pane.y - i - 1;
        line.x1 = slot->pane.x + slot->pane.width;
        line.y1 = slot->pane.y - i - 1;
        GuideSortLine(&line, &g_OrderingTables[g_Buffer], slot->depth);
        line.x0 = slot->pane.x - 1;
        line.y0 = slot->pane.y + slot->pane.height + i;
        line.x1 = slot->pane.x + slot->pane.width;
        line.y1 = slot->pane.y + slot->pane.height + i;
        GuideSortLine(&line, &g_OrderingTables[g_Buffer], slot->depth);
        line.x0 = slot->pane.x - i - 1;
        line.y0 = slot->pane.y - 1;
        line.x1 = slot->pane.x - i - 1;
        line.y1 = slot->pane.y + slot->pane.height;
        GuideSortLine(&line, &g_OrderingTables[g_Buffer], slot->depth);
        line.x0 = slot->pane.x + slot->pane.width + i;
        line.y0 = slot->pane.y - 1;
        line.x1 = slot->pane.x + slot->pane.width + i;
        line.y1 = slot->pane.y + slot->pane.height;
        GuideSortLine(&line, &g_OrderingTables[g_Buffer], slot->depth);
    }
}

// Selects the next open window, or with direction 0 the previous one.
s32 GuideSelectNextSprite(s16 direction) {
    s32 i;
    s16 old;

    for (i = 0; i < g_SpriteCount; i++) {
        if (g_SpriteSlots[i].flags & SPRITE_ACTIVE && g_SpriteSlots[i].selected) {
            old = i;
            if (direction == 0) {
                if (i == 0) {
                    return -1;
                }
                for (i--; i >= 0; i--) {
                    if (g_SpriteSlots[i].flags & SPRITE_ACTIVE) {
                        g_SpriteSlots[i].selected = 1;
                        g_SpriteSlots[old].selected = 0;
                        return i;
                    }
                }
            } else {
                for (i++; i < g_SpriteCount; i++) {
                    if (g_SpriteSlots[i].flags & SPRITE_ACTIVE) {
                        g_SpriteSlots[i].selected = 1;
                        g_SpriteSlots[old].selected = 0;
                        return i;
                    }
                }
            }
        }
    }
    return -1;
}
