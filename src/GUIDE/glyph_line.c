//! PSYQ=4.0 G=8 COMM=true O=2 CC1=2.6.3
#include "glyph.h"

u32 g_LinePixelX;
extern u32 g_LinePixels[][80];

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
void GuideBlitFullGlyph(u16 code, u32 ink, u32 paper, u16 height) {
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

void GuideBlitHalfGlyph(u16 code, u32 ink, u32 paper, u16 height) {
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
