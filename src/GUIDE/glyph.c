//! PSYQ=4.0 G=8 COMM=true O=2 CC1=2.6.3
#include "glyph.h"
#include <libgpu.h>

typedef struct {
    u16 code;
    u16 index;
} GuideGlyphRange;

extern GuideGlyphRange g_GlyphRanges[];
extern GuideGlyphRange g_SpecialGlyphs[];
extern u32 g_BlankGlyph[];
extern u16 g_HalfCodes[];
extern s32 g_HalfCount;
extern u32 g_HalfPixels[];

extern s32 g_Font84BECount;
extern u16 g_Font84BECodes[];
extern u32 g_Font84BEPixels[];
extern s32 g_Font875DCount;
extern u16 g_Font875DCodes[];
extern u32 g_Font875DPixels[];
extern s32 g_Font9872Count;
extern u16 g_Font9872Codes[];
extern u32 g_Font9872Pixels[];
extern s32 g_FontEAA4Count;
extern u16 g_FontEAA4Codes[];
extern u32 g_FontEAA4Pixels[];
extern s32 g_FontEC3BCount;
extern u16 g_FontEC3BCodes[];
extern u32 g_FontEC3BPixels[];

// The caller must pass a code in the table. There is no failure exit.
s32 GuideFindGlyph(u16 code, u16* codes, s32 last) {
    s32 first = 0;
    s32 mid = last / 2;

    while (code != codes[mid]) {
        if (code < codes[mid]) {
            last = mid - 1;
        } else {
            first = mid + 1;
        }
        mid = (first + last) / 2;
    }
    return mid;
}

// Find the last range starting at or below code. Codes below the first range return -1.
s32 GuideFindGlyphRange(u16 code, s32 last) {
    s32 mid = 0;
    s32 first = 0;

    while (first <= last) {
        mid = (first + last) / 2;
        if (code < g_GlyphRanges[mid].code) {
            last = mid - 1;
        } else if (code > g_GlyphRanges[mid].code) {
            first = mid + 1;
        } else {
            return mid;
        }
    }
    if (code < g_GlyphRanges[mid].code) {
        mid--;
    }
    return mid;
}

// Each full-width bitmap uses two bytes per row, rounded up to a whole word.
u32* GuideFullGlyph(u16 code, u16 height) {
    s32 index;

    if (code <= 0x84BE) {
        index = GuideFindGlyph(code, g_Font84BECodes, g_Font84BECount - 1);
        return g_Font84BEPixels + index * ((height + 1) / 2);
    }
    if (code <= 0x875D) {
        index = GuideFindGlyph(code, g_Font875DCodes, g_Font875DCount - 1);
        return g_Font875DPixels + index * ((height + 1) / 2);
    }
    if (code <= 0x9872) {
        index = GuideFindGlyph(code, g_Font9872Codes, g_Font9872Count - 1);
        return g_Font9872Pixels + index * ((height + 1) / 2);
    }
    if (code <= 0xEAA4) {
        index = GuideFindGlyph(code, g_FontEAA4Codes, g_FontEAA4Count - 1);
        return g_FontEAA4Pixels + index * ((height + 1) / 2);
    }
    if (code <= 0xEC3B) {
        index = GuideFindGlyph(code, g_FontEC3BCodes, g_FontEC3BCount - 1);
        return g_FontEC3BPixels + index * ((height + 1) / 2);
    }
    return (u32*)-1;
}

u32* GuideHalfGlyph(u16 code, u16 height) {
    u16 mapped = 0;
    s32 i;
    s32 index;

    if (code == 0x20) {
        return g_BlankGlyph;
    }
    if (code >= 0x8140 && code <= 0x8197) {
        for (i = 0; i < 46; i++) {
            if (g_SpecialGlyphs[i].code == code) {
                mapped = g_SpecialGlyphs[i].index;
            }
        }
    } else if (code >= 0x824F && code <= 0x8396) {
        for (i = 46; i < 52; i++) {
            if (code >= g_SpecialGlyphs[i].code) {
                mapped = g_SpecialGlyphs[i].index + (code - g_SpecialGlyphs[i].code);
            }
        }
    } else {
        i = GuideFindGlyphRange(code, 45);
        mapped = code + g_GlyphRanges[i].index - g_GlyphRanges[i].code;
    }
    index = GuideFindGlyph(mapped, g_HalfCodes, g_HalfCount - 1);
    return g_HalfPixels + index * ((height + 3) / 4);
}

// Convert each source byte to eight 4-bit pixels. The extra background row separates lines.
void GuideExpandFullGlyph(u16 code, u32* dst, s32 width, u32 ink, u32 paper, u16 height) {
    u8* bitmap = (u8*)GuideFullGlyph(code, height);
    s32 i;
    s32 bit;
    u32 pixels;
    s32 shift;

    for (i = 0; i < height * 2; i++) {
        pixels = 0;
        for (bit = 7; bit >= 0; bit--) {
            shift = (7 - bit) * 4;
            if ((*bitmap >> bit) & 1) {
                pixels += ink << shift;
            } else {
                pixels += paper << shift;
            }
        }
        bitmap++;
        *dst++ = pixels;
    }
    for (i = 0; i < 2; i++) {
        *dst = 0;
        for (bit = 0; bit < 8; bit++) {
            *dst |= paper << (bit * 4);
        }
        dst++;
    }
}

// Like the other one, but it was left without a type: an int that is never returned.
s32 GuideExpandHalfGlyph(u16 code, u32* dst, s32 width, u32 ink, u32 paper, u16 height) {
    u8* bitmap = (u8*)GuideHalfGlyph(code, height);
    s32 i;
    s32 bit;
    u32 pixels;
    s32 shift;

    for (i = 0; i < height; i++) {
        pixels = 0;
        for (bit = 7; bit >= 0; bit--) {
            shift = (7 - bit) * 4;
            if ((*bitmap >> bit) & 1) {
                pixels += ink << shift;
            } else {
                pixels += paper << shift;
            }
        }
        bitmap++;
        *dst++ = pixels;
    }
    *dst = 0;
    for (i = 0; i < 8; i++) {
        *dst |= paper << (i * 4);
    }
}

// Loads each character on its own. @ makes the next one narrow, _ is a space.
void GuideDrawCharacters(s32 x, s32 y, u32 ink, u32 paper, u16 height, u8* text) {
    s32 column = x, row = y;
    u32 pixels[(height + 1) * 4];
    RECT rect = {0, 0, 4, height + 1};

    while (*text != 0) {
        if (*text == '\n') {
            column = x;
            row += height + 1;
            text++;
        } else if (*text == '@') {
            text++;
            if (GUIDE_SJIS_LEAD(*text)) {
                GuideExpandHalfGlyph(text[0] << 8 | text[1], pixels, 0, ink, paper, height);
                text += 2;
                rect.w = 2;
                rect.x = column;
                rect.y = row;
                LoadImage(&rect, pixels);
                DrawSync(0);
                column += 2;
            } else {
                GuideExpandHalfGlyph(*text, pixels, 0, ink, paper, height);
                text++;
                rect.w = 2;
                rect.x = column;
                rect.y = row;
                LoadImage(&rect, pixels);
                DrawSync(0);
                column += 2;
            }
        } else if (*text == 0x87 || GUIDE_SJIS_LEAD(*text)) {
            GuideExpandFullGlyph(text[0] << 8 | text[1], pixels, 0, ink, paper, height);
            text += 2;
            rect.w = 4;
            rect.x = column;
            rect.y = row;
            LoadImage(&rect, pixels);
            DrawSync(0);
            column += 4;
        } else if (*text == '_') {
            GuideExpandHalfGlyph(' ', pixels, 0, ink, paper, height);
            rect.w = 2;
            rect.x = column;
            rect.y = row;
            LoadImage(&rect, pixels);
            DrawSync(0);
            column += 2;
            text++;
            LoadImage(&rect, pixels);
            DrawSync(0);
            column += 2;
            text++;
        } else if (*text == '\r') {
            text++;
        } else {
            GuideExpandHalfGlyph(*text, pixels, 0, ink, paper, height);
            text++;
            rect.w = 2;
            rect.x = column;
            rect.y = row;
            LoadImage(&rect, pixels);
            DrawSync(0);
            column += 2;
        }
    }
}
