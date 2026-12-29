//! PSYQ=4.0 G=8 COMM=true O=1 CC1=2.6.3
#include "page.h"

s32 g_MaxDepth;

typedef struct {
    u32 attribute;
    s16 x, y;
    u16 width, height;
    u16 tpage;
    u8 u, v;
    s16 clutX, clutY;
    u8 r, g, b;
    s16 centerX, centerY;
    s16 scaleX, scaleY;
    s32 rotate;
} GuideSprite;

extern GuideSprite g_BackgroundSprites[];

u8* GuidePacketCursor(void);
void GsSetWorkBase(PACKET* packet);
void GsSortFastSprite(GuideSprite* sprite, GsOT* table, u16 depth);
void GuideDrawVoice(GuidePage* page);

void GuideDraw(GuidePage* page, s32 active) {
    RECT rect;
    DR_MOVE* move;
    s32 i;

    if (active && page->flags & PAGE_OVERLAY) {
        i = g_PageCounter - 1;
        while (g_PageHistory[i]->flags & PAGE_OVERLAY) {
            i--;
        }
        for (; i < g_PageCounter; i++) {
            GuideDraw(g_PageHistory[i], 0);
        }
    }
    if ((page->flags & (PAGE_WIDE_BACKGROUND | PAGE_BACKGROUND)) == (PAGE_WIDE_BACKGROUND | PAGE_BACKGROUND)) {
        move = (DR_MOVE*)GuidePacketCursor();
        rect.x = page->width;
        rect.y = 0;
        rect.w = page->width;
        rect.h = page->height;
        SetDrawMove(move, &rect, 0, g_Buffer * 240);
        GsSetWorkBase((PACKET*)(move + 1));
        AddPrim(g_OrderingTables[g_Buffer].org + g_MaxDepth, move);
    } else if (page->flags & PAGE_WIDE_BACKGROUND) {
        for (i = 0; i < (page->width + 127) / 128; i++) {
            GsSortFastSprite(&g_BackgroundSprites[i], &g_OrderingTables[g_Buffer], g_MaxDepth);
        }
    } else if (page->flags & PAGE_BACKGROUND) {
        for (i = 0; i < (page->width + 255) / 256; i++) {
            GsSortFastSprite(&g_BackgroundSprites[i], &g_OrderingTables[g_Buffer], g_MaxDepth);
        }
    }
    if (page->draw) {
        page->draw(page);
    }
    for (i = 0; i < page->count; i++) {
        if (page->entries[i].draw) {
            page->entries[i].draw(&page->entries[i], page->entries[i].item);
        } else {
            page->entries[i].item->draw(page->entries[i].item);
        }
    }
    if (active) {
        GuideDrawVoice(page);
    }
}
