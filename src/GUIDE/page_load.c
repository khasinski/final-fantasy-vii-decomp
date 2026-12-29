//! PSYQ=4.0 G=8 COMM=true O=1 CC1=2.6.3
#include "page.h"

enum { IMAGE_LOAD_PIXELS = 2, IMAGE_LOAD_CLUT = 4, IMAGE_KEEP_CLUT = 8 };

// The slots of the page workspace are smaller than the items of a scrolling list.
typedef struct {
    u8 bytes[272];
} GuideItemSlot;

#define ITEM(slot) ((GuideListItem*)&((GuideItemSlot*)g_GuideConfig->workspace)[slot])

s32 g_FadeLevel;
extern GuideSprite g_BackgroundSprites[];

s32 GuideUnpack(s32 size, u8* src, u8* dest);
void GuideInitListItem(GuideListItem* item, s32* data);

void GuideLoadPageImage(GuidePageImage* image) {
    TIM_IMAGE tim;
    RECT rect;

    GuideUnpack(image->archive[image->index].size, (u8*)(image->archive[image->index].offset + (s32)image->archive),
                image->buffer);
    if (image->flags) {
        DrawSync(0);
        OpenTIM((u_long*)image->buffer);
        ReadTIM(&tim);
        if (image->flags & IMAGE_LOAD_PIXELS) {
            if (image->pixels.at.x != -1) {
                rect.x = image->pixels.at.x;
                rect.y = image->pixels.at.y;
                rect.w = tim.prect->w;
                rect.h = tim.prect->h;
            } else {
                rect = *tim.prect;
            }
            LoadImage(&rect, tim.paddr);
            DrawSync(0);
        }
        if (image->flags & IMAGE_LOAD_CLUT) {
            if (image->clutX != -1) {
                rect.x = image->clutX;
                rect.y = image->clutY;
                rect.w = tim.crect->w;
                rect.h = 1;
            } else {
                rect = *tim.crect;
                image->clutX = tim.crect->x;
                image->clutY = tim.crect->y;
            }
            // The second copy keeps the colors for GuideFadePage.
            LoadImage(&rect, tim.caddr);
            DrawSync(0);
            rect.y++;
            LoadImage(&rect, tim.caddr);
            DrawSync(0);
        }
    }
}

void GuideInitEntry(GuideListEntry* entry, s32 slot) {
    s32* offset;
    s32 data;

    if (entry->index != -1) {
        data = (s32)entry->data;
        offset = (s32*)(entry->index * 8 + data);
        GuideInitListItem(ITEM(slot), entry->data + *offset / 4);
        entry->item = ITEM(slot);
        entry->ready = 1;
        if (entry->width != -1) {
            ITEM(slot)->setSize(ITEM(slot), entry->width, entry->height);
        }
        if (entry->frame != -1) {
            ITEM(slot)->setFrame(ITEM(slot), entry->frame);
        }
        ITEM(slot)->x += entry->x;
        ITEM(slot)->y += entry->y;
        ITEM(slot)->depth = entry->depth;
    }
    if (entry->init) {
        entry->init(entry, entry->item);
    }
}

void GuideLoadPage(GuidePage* page, s32 mode) {
    RECT rect;
    s32 i;
    s32 slot;

    g_FadeLevel = 31;
    if (page->prepare) {
        page->prepare();
    }
    if (page->flags & PAGE_WIDE_BACKGROUND) {
        rect.x = 896;
        rect.y = 0;
        rect.w = 64;
        rect.h = 240;
        MoveImage(&rect, 960, 256);
        DrawSync(0);
    }
    for (i = 0; i < page->imageCount; i++) {
        GuideLoadPageImage(&page->images[i]);
        if (page->flags & PAGE_WIDE_BACKGROUND && page->width == 640 && page->images[i].pixels.word == 640) {
            rect.x = 896;
            rect.y = 0;
            rect.w = 64;
            rect.h = 240;
            MoveImage(&rect, 960, 256);
            DrawSync(0);
        }
    }
    slot = 0;
    if (page->flags & PAGE_OVERLAY) {
        // The pages below an overlay keep their items.
        i = g_PageCounter - 1;
        do {
            slot += g_PageHistory[i]->count;
            i--;
        } while (g_PageHistory[i + 1]->flags & PAGE_OVERLAY);
    }
    for (i = 0; i < page->count; i++) {
        GuideInitEntry(&page->entries[i], i + slot);
    }
    if (page->flags & PAGE_WIDE_BACKGROUND) {
        for (i = 0; i < (page->width + 127) / 128; i++) {
            g_BackgroundSprites[i].attribute = 0x1000040;
            g_BackgroundSprites[i].x = i * 128 - page->width / 2;
            g_BackgroundSprites[i].y = -page->height / 2;
            g_BackgroundSprites[i].width = 128;
            g_BackgroundSprites[i].height = 240;
            g_BackgroundSprites[i].u = 0;
            g_BackgroundSprites[i].v = 0;
            g_BackgroundSprites[i].clutX = 0;
            g_BackgroundSprites[i].clutY = 480;
            g_BackgroundSprites[i].r = g_BackgroundSprites[i].g = g_BackgroundSprites[i].b = 128;
            g_BackgroundSprites[i].tpage = page->width / 64 + i;
            if (page->width == 640 && i == 4) {
                g_BackgroundSprites[i].tpage = 31;
            }
        }
    } else if (page->flags & PAGE_BACKGROUND) {
        for (i = 0; i < (page->width + 255) / 256; i++) {
            g_BackgroundSprites[i].attribute = 0x40;
            g_BackgroundSprites[i].x = i * 256 - page->width / 2;
            g_BackgroundSprites[i].y = -page->height / 2;
            g_BackgroundSprites[i].width = 256;
            g_BackgroundSprites[i].height = 240;
            g_BackgroundSprites[i].u = 0;
            g_BackgroundSprites[i].v = 0;
            g_BackgroundSprites[i].clutX = 0;
            g_BackgroundSprites[i].clutY = 480;
            g_BackgroundSprites[i].r = g_BackgroundSprites[i].g = g_BackgroundSprites[i].b = 128;
            g_BackgroundSprites[i].tpage = page->width / 64 + i;
        }
    }
    DrawSync(0);
    if (page->enter) {
        page->enter(page, mode);
    }
}

// Shifts the palettes of the current page towards black. Level 31 restores them.
void GuideFadePage(s32 level) {
    u32 count = g_CurrentPage->imageCount;
    GuidePageImage* image = g_CurrentPage->images;
    RECT rect = {0, 0, 256, 1};
    u16* colors = (u16*)&((u8*)g_GuideConfig->buffer)[g_GuideConfig->capacity - 512];
    u32 i;
    u32 j;
    s32 red, green, blue;
    u16 pixel;
    s32 color;

    DrawSync(0);
    if (level != g_FadeLevel) {
        g_FadeLevel = level;
        for (i = 0; i < count; i++, image++) {
            if (image->flags & IMAGE_LOAD_CLUT && !(image->flags & IMAGE_KEEP_CLUT)) {
                rect.x = image->clutX;
                rect.y = image->clutY + 1;
                StoreImage(&rect, (u_long*)colors);
                DrawSync(0);
                for (j = 0; j < 256; j++) {
                    pixel = colors[j];
                    if (pixel) {
                        s32 darker;

                        red = colors[j];
                        blue = (u32)(red & 0x7C00) >> 10;
                        green = (u32)(red & 0x3E0) >> 5;
                        red &= 0x1F;
                        darker = blue - 31;
                        blue = darker + level;
                        if (blue < 0) {
                            blue = 0;
                        }
                        if (blue > 31) {
                            blue = 31;
                        }
                        green -= 31;
                        green += level;
                        if (green < 0) {
                            green = 0;
                        }
                        if (green > 31) {
                            green = 31;
                        }
                        red -= 31;
                        red += level;
                        if (red < 0) {
                            red = 0;
                        }
                        if (red > 31) {
                            red = 31;
                        }
                        color = (blue << 10) + (green << 5) + red;
                        if (!color) {
                            color = 1;
                        }
                        if (colors[j] & 0x7FFF && !color) {
                            colors[j] = 0x8000;
                        } else {
                            colors[j] = (colors[j] & 0x8000) + color;
                        }
                    }
                }
                rect.y--;
                LoadImage(&rect, (u_long*)colors);
                DrawSync(0);
            }
        }
    }
}
