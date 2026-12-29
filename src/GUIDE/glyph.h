#ifndef GUIDE_GLYPH_H
#define GUIDE_GLYPH_H

#include "guide.h"

u32* GuideFullGlyph(u16 code, u16 height);
u32* GuideHalfGlyph(u16 code, u16 height);
void GuideBlitFullGlyph(u16 code, u32 ink, u32 paper, u16 height, s32 spaceX, s32 spaceY);
void GuideBlitHalfGlyph(u16 code, u32 ink, u32 paper, u16 height, s32 spaceX, s32 spaceY);

s32 GuideDrawText(s32 x, s32 y, u32 ink, u32 paper, s16 glyphHeight, s16 glyphWidth, s32 spaceX, u32 spaceY, u8* text);

#define GUIDE_SJIS_LEAD(c) (((c) >= 0x81 && (c) <= 0x9F) || ((c) >= 0xE0 && (c) <= 0xFC))

#endif
