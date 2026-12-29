//! PSYQ=4.0 G=8 COMM=true O=1 CC1=2.6.3
#include "guide.h"
#include <libgpu.h>

// The first byte of a two-byte Shift JIS character.
#define IS_KANJI(c) (((c) >= 0x81 && (c) <= 0x9F) || ((c) >= 0xE0 && (c) <= 0xFC))

typedef struct {
    u32 rows[32];
} GuideIcon; // 16 x 16 pixels, 4 bits each

u8* g_DigitIcons;
u8* g_LetterIcons;
extern u8 g_AsciiFont[]; // 16 bytes for each character from the space

u8* GuideKanjiGlyph(u16 code);

void GuideMeasureText(u8* text, s32* columns, s32* rows) {
    s32 widest;
    s32 column;

    widest = 0;
    *rows = 1;
    column = 0;
    while (*text) {
        if (IS_KANJI(*text)) {
            column += 2;
            text += 2;
        } else if (*text == '\n') {
            (*rows)++;
            text++;
            if (widest < column) {
                widest = column;
            }
            column = 0;
        } else {
            column++;
            text++;
        }
    }
    if (widest < column) {
        widest = column;
    }
    *columns = widest;
}

void GuideExpandKanji(u16 code, u32* pixels, s32 unused, s32 color, s32 shade) {
    u8* glyph = GuideKanjiGlyph(code);
    s32 i;
    s32 bit;
    s32 row;
    s32 shift;

    for (i = 0; i < 30; i++) {
        row = 0;
        for (bit = 7; bit >= 0; bit--) {
            shift = (3 - bit / 2) * 8 + (1 - bit % 2) * 4;
            row += (*glyph >> bit) & 1 ? color << shift : shade << shift;
        }
        glyph++;
        *pixels++ = row;
    }
    for (i = 0; i < 2; i++) {
        *pixels = 0;
        for (bit = 0; bit < 8; bit++) {
            *pixels |= shade << (bit * 4);
        }
        pixels++;
    }
}

void GuideExpandAscii(u16 code, u32* pixels, s32 unused, s32 color, s32 shade) {
    u8* glyph = g_AsciiFont + (code - ' ') * 16;
    s32 i;
    s32 bit;
    s32 row;
    s32 shift;

    for (i = 0; i < 15; i++) {
        row = 0;
        for (bit = 7; bit >= 0; bit--) {
            shift = (7 - bit) * 4;
            row += (*glyph >> bit) & 1 ? color << shift : shade << shift;
        }
        glyph++;
        *pixels++ = row;
    }
    *pixels = 0;
    for (i = 0; i < 8; i++) {
        *pixels |= shade << (i * 4);
    }
}

// "@0" to "@9" and "@A" onwards are icons. Two underscores are a wide space.
void GuidePutText(s32 left, s32 top, s32 color, s32 shade, u8* text) {
    u8 pixels[128];
    RECT rect = {0, 0, 4, 16};
    s32 x = left;
    s32 y = top;
    s32 i;

    while (*text) {
        if (*text == '\n') {
            x = left;
            y += 16;
            text++;
        } else if (*text == '@') {
            if (text[1] >= '0' && text[1] <= '9') {
                s32 icon;

                rect.w = 4;
                rect.x = x;
                rect.y = y;
                icon = (text[1] - '0') * sizeof(GuideIcon);
                *(GuideIcon*)pixels = *(GuideIcon*)(icon + (s32)g_DigitIcons);
                for (i = 0; i < 128; i++) {
                    pixels[i] &= color | color << 4;
                }
                LoadImage(&rect, (u_long*)pixels);
                DrawSync(0);
            } else {
                s32 icon;

                rect.w = 4;
                rect.x = x;
                rect.y = y;
                icon = (text[1] - 'A') * sizeof(GuideIcon);
                *(GuideIcon*)pixels = *(GuideIcon*)(icon + (s32)g_LetterIcons);
                for (i = 0; i < 128; i++) {
                    pixels[i] &= color | color << 4;
                }
                LoadImage(&rect, (u_long*)pixels);
                DrawSync(0);
            }
            text += 2;
            x += 4;
        } else if (IS_KANJI(*text)) {
            GuideExpandKanji(*text << 8 | text[1], (u32*)pixels, 0, color, shade);
            rect.w = 4;
            rect.x = x;
            rect.y = y;
            LoadImage(&rect, (u_long*)pixels);
            DrawSync(0);
            text += 2;
            x += 4;
        } else if (*text == '_') {
            GuideExpandAscii(' ', (u32*)pixels, 0, color, shade);
            rect.w = 2;
            rect.x = x;
            rect.y = y;
            LoadImage(&rect, (u_long*)pixels);
            DrawSync(0);
            x += 2;
            text++;
            // The original does not move the rectangle for the second half.
            LoadImage(&rect, (u_long*)pixels);
            DrawSync(0);
            x += 2;
            text++;
        } else {
            GuideExpandAscii(*text, (u32*)pixels, 0, color, shade);
            rect.w = 2;
            rect.x = x;
            rect.y = y;
            LoadImage(&rect, (u_long*)pixels);
            DrawSync(0);
            x += 2;
            text++;
        }
    }
}

void GuideSetLetterIcons(u_long* tim) {
    TIM_IMAGE image;

    OpenTIM(tim);
    ReadTIM(&image);
    g_LetterIcons = (u8*)image.paddr;
}

void GuideSetDigitIcons(u_long* tim) {
    TIM_IMAGE image;

    OpenTIM(tim);
    ReadTIM(&image);
    g_DigitIcons = (u8*)image.paddr;
}
