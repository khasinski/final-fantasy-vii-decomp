//! PSYQ=4.0 G=8 COMM=true O=2 CC1=2.6.3
#include "glyph.h"
#include <libgpu.h>

#define LINE_WORDS 80 // of eight pixels

u32 g_LineWidth;
u32 g_LinePixelX;
extern u32 g_LinePixels[][LINE_WORDS];

// Pack eight 4-bit pixels into one word, most significant source bit first.
static inline u32 ExpandByte(u8* bitmap, u32 ink, u32 paper) {
    s32 bit;
    u32 pixels = 0;
    s32 shift;

    for (bit = 7; bit >= 0; bit--) {
        shift = (7 - bit) * 4;
        if ((*bitmap >> bit) & 1) {
            pixels += ink << shift;
        } else {
            pixels += paper << shift;
        }
    }
    return pixels;
}

// A glyph can start between words. Add the overflow to the following word.
void GuideBlitFullGlyph(u16 code, u32 ink, u32 paper, u16 height, s32 spaceX, s32 spaceY) {
    u8* bitmap = (u8*)GuideFullGlyph(code, height);
    s32 offset = g_LinePixelX & 7;
    s32 row, i;
    s32 word;
    u32 pixels;

    for (row = 0; row < height; row++) {
        word = g_LinePixelX >> 3;
        for (i = 0; i < 2; i++) {
            pixels = ExpandByte(bitmap, ink, paper);
            g_LinePixels[row][word++] += pixels << (offset * 4);
            if (offset) {
                g_LinePixels[row][word] += pixels >> ((8 - offset) * 4);
            }
            bitmap++;
        }
    }
}

void GuideBlitHalfGlyph(u16 code, u32 ink, u32 paper, u16 height, s32 spaceX, s32 spaceY) {
    u8* bitmap = (u8*)GuideHalfGlyph(code, height);
    s32 offset = g_LinePixelX & 7;
    s32 row;
    s32 word;
    u32 pixels;

    for (row = 0; row < height; row++) {
        word = g_LinePixelX >> 3;
        pixels = ExpandByte(bitmap, ink, paper);
        bitmap++;
        g_LinePixels[row][word++] += pixels << (offset * 4);
        if (offset) {
            g_LinePixels[row][word] += pixels >> ((8 - offset) * 4);
        }
    }
}

// Loads the finished line of the text and the empty rows below it.
#define LOAD_LINE()                                                                                                    \
    count = 0;                                                                                                         \
    words = (g_LineWidth + 7) / 8;                                                                                     \
    rect.x = column;                                                                                                   \
    rect.y = row;                                                                                                      \
    rect.w = words * 2;                                                                                                \
    for (i = 0; i < height; i++) {                                                                                     \
        for (j = 0; j < words; j++) {                                                                                  \
            pixels[count++] = g_LinePixels[i][j];                                                                      \
        }                                                                                                              \
    }                                                                                                                  \
    for (i = 0; i < spaceY; i++) {                                                                                     \
        for (j = 0; j < words; j++) {                                                                                  \
            pixels[count++] = 0;                                                                                       \
        }                                                                                                              \
    }                                                                                                                  \
    LoadImage(&rect, pixels)

// Puts whole lines together before they are loaded. @ makes the next character narrow, _ is a space.
s32 GuideDrawText(s32 x, s32 y, u32 ink, u32 paper, s16 glyphHeight, s16 glyphWidth, s32 spaceX, u32 spaceY, u8* text) {
    u16 height = glyphHeight, width = glyphWidth;
    s32 column = x, row = y;
    s32 i, j;
    s32 result;
    s16 count, words;
    u32 pixels[(height + spaceY) * LINE_WORDS];
    RECT rect = {0, 0, 4, height + spaceY};

    g_LineWidth = 0;
    g_LinePixelX = 0;
    for (i = 0; i < height; i++) {
        for (j = 0; j < LINE_WORDS; j++) {
            g_LinePixels[i][j] = 0;
        }
    }
    while (*text != 0) {
        g_LinePixelX = g_LineWidth;
        if (*text == '\n') {
            LOAD_LINE();
            text++;
            column = x;
            row += height + spaceY;
            for (i = 0; i < 15; i++) {
                for (j = 0; j < (g_LineWidth + 7) / 8; j++) {
                    g_LinePixels[i][j] = 0;
                }
            }
            g_LineWidth = 0;
            g_LinePixelX = 0;
            DrawSync(0);
        } else if (*text == '@') {
            text++;
            if (GUIDE_SJIS_LEAD(*text)) {
                GuideBlitHalfGlyph(text[0] << 8 | text[1], ink, paper, height, spaceX, spaceY);
                text += 2;
                g_LineWidth += (width + 1) / 2 + spaceX;
            } else {
                GuideBlitHalfGlyph(*text, ink, paper, height, spaceX, spaceY);
                text++;
                g_LineWidth += (width + 1) / 2 + spaceX;
            }
        } else if (*text == 0x87) {
            GuideBlitFullGlyph(text[0] << 8 | text[1], ink, paper, height, spaceX, spaceY);
            text += 2;
            g_LineWidth += width + spaceX;
        } else if (GUIDE_SJIS_LEAD(*text)) {
            GuideBlitFullGlyph(text[0] << 8 | text[1], ink, paper, height, spaceX, spaceY);
            text += 2;
            g_LineWidth += width + spaceX;
        } else if (*text == '_') {
            GuideBlitHalfGlyph(' ', ink, paper, height, spaceX, spaceY);
            GuideBlitHalfGlyph(' ', ink, paper, height, spaceX, spaceY);
            text += 2;
            g_LineWidth += ((width + 1) / 2 + spaceX) * 2;
        } else if (*text == '\r') {
            text++;
        } else {
            GuideBlitHalfGlyph(*text, ink, paper, height, spaceX, spaceY);
            text++;
            g_LineWidth += (width + 1) / 2 + spaceX;
        }
    }
    // The grid ignores the result. The original leaves zero for an empty final line
    // and the return value of DrawSync after a final upload.
    result = g_LineWidth;
    if (result != 0) {
        LOAD_LINE();
        result = DrawSync(0);
    }
    return result;
}
