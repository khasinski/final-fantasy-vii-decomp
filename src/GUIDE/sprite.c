//! PSYQ=4.0 G=8 COMM=true O=1 CC1=2.6.3
#include "monster.h"

typedef struct {
    u8 mode, r, g, b;
} SpriteColor;

typedef struct {
    u32 pad00;
    u16 selected;
    u16 state;
    s16 flags;
    u8 pad0A[6];
    RECT rect;
    u8 r, g, b;
    u8 pad1B[13];
    u8 r2, g2, b2;
    u8 pad2B;
    SpriteColor base, secondary, highlight, secondaryHighlight;
    u8 pad3C[24];
    RECT target;
    s16 x, y, stepX, stepY;
    u8 pad64[32];
} SpriteSlot;

enum { SPRITE_VISIBLE = 2, SPRITE_ACTIVE = 0x8000, SPRITE_KEEP = 0x482 };

extern SpriteSlot g_SpriteSlots[];
s32 g_SpriteCount;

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
    g_SpriteSlots[sprite].rect.x = x - 256;
    g_SpriteSlots[sprite].rect.y = y - 120;
    g_SpriteSlots[sprite].rect.w = w;
    g_SpriteSlots[sprite].rect.h = h;
    if (g_SpriteSlots[sprite].flags & 1) {
        g_SpriteSlots[sprite].rect.x = x - 256 + w / 2;
        g_SpriteSlots[sprite].rect.y = y - 120 + h / 2;
        g_SpriteSlots[sprite].rect.w = 0;
        g_SpriteSlots[sprite].rect.h = 0;
    } else if (g_SpriteSlots[sprite].flags & 0x100) {
        g_SpriteSlots[sprite].rect.h = 0;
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
    g_SpriteSlots[sprite].r = r;
    g_SpriteSlots[sprite].g = g;
    g_SpriteSlots[sprite].b = b;
    g_SpriteSlots[sprite].base.mode = 1;
    g_SpriteSlots[sprite].base.r = r;
    g_SpriteSlots[sprite].base.g = g;
    g_SpriteSlots[sprite].base.b = b;
    g_SpriteSlots[sprite].base.mode |= mode;
}

void GuideSetSpriteHighlight(s16 sprite, u8 r, u8 g, u8 b) {
    g_SpriteSlots[sprite].highlight.mode = 1;
    g_SpriteSlots[sprite].highlight.r = r;
    g_SpriteSlots[sprite].highlight.g = g;
    g_SpriteSlots[sprite].highlight.b = b;
}

void GuideClearSpriteHighlight(s16 sprite) { g_SpriteSlots[sprite].highlight.mode = 0; }

void GuideSetSpriteSecondaryColor(s16 sprite, u8 r, u8 g, u8 b) {
    g_SpriteSlots[sprite].r2 = r;
    g_SpriteSlots[sprite].g2 = g;
    g_SpriteSlots[sprite].b2 = b;
    g_SpriteSlots[sprite].secondary.mode = 1;
    g_SpriteSlots[sprite].secondary.r = r;
    g_SpriteSlots[sprite].secondary.g = g;
    g_SpriteSlots[sprite].secondary.b = b;
}

void GuideSetSpriteSecondaryHighlight(s16 sprite, u8 r, u8 g, u8 b) {
    g_SpriteSlots[sprite].secondaryHighlight.mode = 1;
    g_SpriteSlots[sprite].secondaryHighlight.r = r;
    g_SpriteSlots[sprite].secondaryHighlight.g = g;
    g_SpriteSlots[sprite].secondaryHighlight.b = b;
}

void GuideClearSpriteSecondaryHighlight(s16 sprite) { g_SpriteSlots[sprite].secondaryHighlight.mode = 0; }
