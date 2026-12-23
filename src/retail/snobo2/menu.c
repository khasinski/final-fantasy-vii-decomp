//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "menu.h"

extern u8 g_SnowRunTimeText[];
extern u8 g_SnowNoRunTimeText[];
extern u8 g_SnowBestTimeText[];
extern u8 g_SnowNoBestTimeText[];
extern u8 g_SnowSpeedText[];
extern SnowMenu g_SnowMenus[];
extern SnowPicture g_SnowCoursePictures[];
extern u8* g_SnowScoreNames[SNOW_LINES];
extern u8* g_SnowScoreTexts[SNOW_LINES];
extern s16 g_SnowScoreLines[SNOW_LINES];
extern u8 g_SnowRecordTitle[];
extern u8 g_SnowRecordText[];
extern u8 g_SnowNoRecordText[];
extern u8* g_SnowRankNames[SNOW_LINES];
extern SnowGlyph g_SnowGlyphs[];

void SnowDrawText(u8* text, s32 x, s32 y, s32 color);
u8* SnowDrawOutline(SnowPanel* panel, u8* prim, u_long* ot);
u8* SnowDrawDot(SnowPanel* panel, u8* prim, u_long* ot);

// Seven packed digits in pairs followed by a group of three. Leave both separators in place.
void SnowWriteDigits(u8* dst, u32 value, s32 zero);

void SnowDrawTimes(u32 time, s16 x, s16 y) {
    SnowDrawText("\x1C", x, y, 0x808080);
    SnowDrawText("\x1E", x, y + 14, 0x808080);
    x += 36;
    if (g_Snow2CourseIdx) {
        SnowWriteDigits(g_SnowRunTimeText, time, 0x10);
        SnowDrawText(g_SnowRunTimeText, x, y, 0x808080);
    } else {
        SnowDrawText(g_SnowNoRunTimeText, x, y, 0x808080);
    }
    time = g_SnowBestTimes[g_Snow2CourseIdx - 1];
    if (g_Snow2CourseIdx && time) {
        SnowWriteDigits(g_SnowBestTimeText, time, '0');
        SnowDrawText(g_SnowBestTimeText, x, y + 14, 0x808080);
    } else {
        SnowDrawText(g_SnowNoBestTimeText, x, y + 14, 0x808080);
    }
}

void SnowWriteDigits(u8* dst, u32 value, s32 zero) {
    dst[0] = zero + (value >> 28);
    dst[1] = zero + ((value >> 24) & 15);
    dst[3] = zero + ((value >> 20) & 15);
    dst[4] = zero + ((value >> 16) & 15);
    dst[6] = zero + ((value >> 12) & 15);
    dst[7] = zero + ((value >> 8) & 15);
    dst[8] = zero + ((value >> 4) & 15);
}

// Three packed digits, with blanks for the leading zeros.
void SnowDrawSpeed(u16 speed, s16 x, s16 y) {
    s16 i;
    s32 shift;

    for (i = 1, shift = 8; i < 4; i++, shift -= 4) {
        g_SnowSpeedText[i] = ((speed >> shift) & 0xF) + 0x10;
    }
    for (i = 1; i < 3; i++) {
        if (g_SnowSpeedText[i] != 0x10) {
            break;
        }
        g_SnowSpeedText[i] = '@';
    }
    SnowDrawText(g_SnowSpeedText, x, y, 0x808080);
}

void SnowDrawMenu(s32 id, s32 choice) {
    SnowMenu* menu = &g_SnowMenus[id];
    s32 x;
    s32 y;
    s32 i;
    s32 level;
    s32 chosen;

    level = g_SnowFrameCounter << menu->pulse;
    level &= 0x1F;
    x = menu->x - (menu->width >> 1);
    y = menu->y;
    if (level > 16) {
        level = 32 - level;
    }
    level = level * 2 + 0x60;
    chosen = SNOW_GREY(level);
    for (i = 0; i < menu->count; i++, y += 12) {
        SnowDrawText(menu->items[i], x, y, i == choice ? chosen : 0x505050);
    }
    SnowDrawText(">", x - 9, choice * 12 + menu->y, chosen);
    SNOW_PANEL->x = -(menu->width + 32) / 2;
    SNOW_PANEL->y = menu->y - 6;
    SNOW_PANEL->width = menu->width + 32;
    SNOW_PANEL->height = menu->count * 12 + 8;
    SnowDrawPanel(SNOW_PANEL, 0x100, &g_SnoboOt[1]);
}

// A sign and the mode that takes it from its texture page. The signs get lighter and darker again every 16 frames.
static inline void SnowDrawSign(u32 color, u32 xy, u32 uvClut, u32 wh) {
    SnowSprite* sprite = (SnowSprite*)g_SnoboPrimPtr;

    SNOW_SET_TAG(sprite, 4);
    sprite->colorCode = color | 0x66000000;
    sprite->xy = xy;
    sprite->uvClut = uvClut;
    sprite->wh = wh;
    addPrim(&g_SnoboOt[1], sprite);
    sprite++;
    SNOW_SET_TAG(sprite, 1);
    ((SnowDrawMode*)sprite)->mode = 0xE1000498;
    addPrim(&g_SnoboOt[1], sprite);
    g_SnoboPrimPtr = (u8*)((SnowDrawMode*)sprite + 1);
}

void SnowDrawBonusRing(s32 frame) {
    s32 level = frame & 0xF;

    if (level > 8) {
        level = 16 - level;
    }
    level = level * 16 + 0x40;
    frame = SNOW_GREY(level);
    SnowDrawSign(frame, 0xFFC8FFA2, 0x79C00000, 0x003100BC);
}

void Snow2DrawBannerB(s32 frame) {
    s32 level = frame & 0xF;

    if (level > 8) {
        level = 16 - level;
    }
    level = level * 16 + 0x40;
    frame = SNOW_GREY(level);
    SnowDrawSign(frame, 0xFFCBFF92, 0x79C03200, 0x004A00E6);
}

void SnowDrawBonusStars(s32 frame) {
    s32 level = frame & 0xF;

    if (level > 8) {
        level = 16 - level;
    }
    level = level * 16 + 0x40;
    frame = SNOW_GREY(level);
    SnowDrawSign(frame, 0xFFC6FFA6, 0x7A408000, 0x002400B4);
}

void SnowDrawCoursePicture(s32 course) {
    SnowPicture* picture;
    SnowSprite* sprite;

    sprite = (SnowSprite*)g_SnoboPrimPtr;
    picture = &g_SnowCoursePictures[course];
    SNOW_SET_TAG(sprite, 4);
    sprite->colorCode = 0x65000000;
    sprite->xy = picture->xy;
    sprite->uvClut = picture->uvClut;
    sprite->wh = picture->wh;
    addPrim(&g_SnoboOt[2], sprite);
    sprite++;
    SNOW_SET_TAG(sprite, 1);
    ((SnowDrawMode*)sprite)->mode = picture->mode;
    addPrim(&g_SnoboOt[2], sprite);
    g_SnoboPrimPtr = (u8*)((SnowDrawMode*)sprite + 1);
}

// The points of the run. The lines appear one after the other.
void SnowDrawScore(SnowPanel* panel, s32 frame, u_long* ot) {
    s32 i;
    s32 level;
    s32 scale;
    s32 points;
    s32 digit;
    u8* text;

    if (frame >= 16) {
        panel->value = ((frame - 16) >> 4) + 1;
        if (panel->value > SNOW_LINES) {
            panel->value = SNOW_LINES;
        }
        for (i = 0; i < panel->value; i++) {
            text = g_SnowScoreTexts[i];
            if (i >= SNOW_BEST_LINE) {
                points = g_SnowBestScores[g_Snow2CourseIdx - 1];
            } else {
                points = g_SnowScore[i];
            }
            if (points >= 100) {
                *(u32*)text = 0x2F303031; // "100/"
            } else {
                text[0] = '@';
                digit = points / 10;
                if (digit) {
                    text[1] = digit + '0';
                } else {
                    text[1] = '@';
                }
                digit = points % 10;
                text[2] = digit + '0';
            }
        }
        for (i = 0; i < panel->value; i++) {
            if (i == SNOW_TOTAL_LINE) {
                level = g_SnowFrameCounter;
                level &= 0x1F;
                if (level > 16) {
                    level = 32 - level;
                }
                level = level * 2 + 0x60;
                level = SNOW_GREY(level);
                panel->color = level;
            } else {
                panel->color = SNOW_TEXT_COLOR;
            }
            SnowDrawText(g_SnowScoreNames[i], -69, g_SnowScoreLines[i], panel->color);
            SnowDrawText(g_SnowScoreTexts[i], -7, g_SnowScoreLines[i], panel->color);
            SnowDrawText("PTS.", 44, g_SnowScoreLines[i], panel->color);
        }
    }
    scale = frame << 4;
    panel->x = -77;
    panel->y = -54;
    panel->width = 153;
    panel->height = 76;
    if (scale > 0x100) {
        scale = 0x100;
    }
    if (scale) {
        SnowDrawPanel(panel, scale, ot);
    }
}

static inline u8* SnowFormatTime(u8* dst, u32 time) {
    dst[0] = (time >> 28) + '0';
    dst[1] = ((time >> 24) & 0xF) + '0';
    dst[3] = ((time >> 20) & 0xF) + '0';
    dst[4] = ((time >> 16) & 0xF) + '0';
    dst[6] = ((time >> 12) & 0xF) + '0';
    dst[7] = ((time >> 8) & 0xF) + '0';
    dst[8] = ((time >> 4) & 0xF) + '0';
    return dst;
}

// The five best times of a course. The new one pulses.
void SnowDrawRecords(s32 course, s32 newRank, s32 frame) {
    s32 lines;
    s32 i;
    s32 level;
    s32 pulse;
    s32 color;
    u32 time;
    u8* text;

    lines = (frame - 16) >> 2;
    if (lines > SNOW_LINES) {
        lines = SNOW_LINES;
    }
    if (lines > 0) {
        level = g_SnowFrameCounter;
        level &= 0x1F;
        if (level > 16) {
            level = 32 - level;
        }
        level = level * 2 + 0x60;
        g_SnowRecordTitle[7] = 'A' + course;
        pulse = SNOW_GREY(level);
        SnowDrawText(g_SnowRecordTitle, -50, -58, SNOW_TEXT_COLOR);
        for (i = 0; i < lines; i++) {
            color = SNOW_TEXT_COLOR;
            if (i == newRank) {
                color = pulse;
            }
            SnowDrawText(g_SnowRankNames[i], -48, i * 14 - 42, color);
            time = g_SnowRecords[course][i];
            if (time) {
                text = SnowFormatTime(g_SnowRecordText, time);
            } else {
                text = g_SnowNoRecordText;
            }
            SnowDrawText(text, -16, i * 14 - 42, color);
        }
    }
    i = frame << 4;
    SNOW_PANEL->x = -62;
    SNOW_PANEL->y = -64;
    SNOW_PANEL->width = 124;
    SNOW_PANEL->height = 92;
    if (i > 0x100) {
        i = 0x100;
    }
    if (i) {
        SnowDrawPanel(SNOW_PANEL, i, &g_SnoboOt[1]);
    }
}

void SnowDrawText(u8* text, s32 x, s32 y, s32 color) {
    SnowSprite* sprite = (SnowSprite*)g_SnoboPrimPtr;
    SnowGlyph* glyph;
    u8 c;
    u32 word; // one variable for two words keeps the first of them in the loop

    while ((c = *text++) != 0) {
        s32 code = c;

        if (code == ' ') {
            x += 4;
        } else {
            word = 0x04000000;
            *(u32*)sprite = word;
            glyph = (SnowGlyph*)((code - 0x10) * sizeof(SnowGlyph) + (u8*)g_SnowGlyphs);
            sprite->colorCode = color | 0x64000000;
            word = SNOW_PAIR(x, y);
            sprite->xy = word;
            sprite->uvClut = glyph->uvClut;
            sprite->wh = glyph->wh;
            addPrim(&g_SnoboOt[1], sprite);
            sprite++;
            x = x + (u8)glyph->wh - 1;
        }
    }
    *(SnowTextMode*)sprite = g_SnowTextMode;
    addPrim(&g_SnoboOt[1], sprite);
    sprite = (SnowSprite*)((SnowTextMode*)sprite + 1);
    g_SnoboPrimPtr = (u8*)sprite;
}

// The frame of a panel, drawn from the middle outwards while it opens.
void SnowDrawPanel(SnowPanel* panel, s32 scale, u_long* ot) {
    u8* prim;
    SnowRect* rect;
    s32 x;
    s32 y;
    s32 endX;
    s32 endY;
    s32 size;
    s16 left;
    s16 top;
    s16 right;
    s16 bottom;

    prim = g_SnoboPrimPtr;
    size = panel->width * scale;
    x = panel->x + (panel->width >> 1) - (size >> 9);
    endX = x + (size >> 8);
    size = panel->height * scale;
    y = panel->y + (panel->height >> 1) - (size >> 9);
    endY = y + (size >> 8);
    left = x;
    top = y;
    right = endX - 1;
    bottom = endY - 1;

    panel->value = 0xE0E0E0;
    panel->points[0].vx = left;
    panel->points[0].vy = y - 2;
    panel->points[1].vx = right;
    panel->points[1].vy = y - 2;
    panel->points[2].vx = right;
    panel->points[2].vy = y - 1;
    panel->points[3].vx = x - 1;
    panel->points[3].vy = y - 1;
    prim = SnowDrawOutline(panel, prim, ot);
    panel->points[0].vx = endX;
    panel->points[0].vy = y - 1;
    panel->points[1].vx = endX;
    panel->points[1].vy = bottom;
    panel->points[2].vx = endX + 1;
    panel->points[2].vy = bottom;
    panel->points[3].vx = endX + 1;
    panel->points[3].vy = top;
    prim = SnowDrawOutline(panel, prim, ot);
    panel->points[0].vx = endX;
    panel->points[0].vy = endY;
    panel->points[1].vx = left;
    panel->points[1].vy = endY;
    panel->points[2].vx = left;
    panel->points[2].vy = endY + 1;
    panel->points[3].vx = right;
    panel->points[3].vy = endY + 1;
    prim = SnowDrawOutline(panel, prim, ot);
    panel->points[0].vx = x - 1;
    panel->points[0].vy = endY;
    panel->points[1].vx = x - 1;
    panel->points[1].vy = top;
    panel->points[2].vx = x - 2;
    panel->points[2].vy = top;
    panel->points[3].vx = x - 2;
    panel->points[3].vy = bottom;
    prim = SnowDrawOutline(panel, prim, ot);
    panel->points[0].vx = left;
    panel->points[0].vy = top;
    prim = SnowDrawDot(panel, prim, ot);
    panel->points[0].vx = right;
    prim = SnowDrawDot(panel, prim, ot);
    panel->points[0].vy = bottom;
    prim = SnowDrawDot(panel, prim, ot);
    panel->points[0].vx = left;
    prim = SnowDrawDot(panel, prim, ot);

    panel->value = 0x202020;
    panel->points[0].vx = left;
    panel->points[0].vy = endY - 2;
    panel->points[1].vx = left;
    panel->points[1].vy = y + 1;
    panel->points[2].vx = left + 1;
    panel->points[2].vy = top;
    panel->points[3].vx = endX - 2;
    panel->points[3].vy = top;
    prim = SnowDrawOutline(panel, prim, ot);
    panel->points[0].vx = left + 2;
    panel->points[0].vy = endY + 2;
    panel->points[1].vx = right;
    panel->points[1].vy = endY + 2;
    panel->points[2].vx = endX + 2;
    panel->points[2].vy = bottom;
    panel->points[3].vx = endX + 2;
    panel->points[3].vy = y + 2;
    prim = SnowDrawOutline(panel, prim, ot);
    panel->points[0].vx = left + 1;
    panel->points[0].vy = y + 1;
    rect = (SnowRect*)SnowDrawDot(panel, prim, ot);
    SNOW_SET_TAG(rect, 3);
    rect->colorCode = 0x62402020;
    rect->xy = SNOW_PAIR(left + 1, top + 1);
    rect->wh = SNOW_PAIR(right - left, bottom - top);
    addPrim(ot, rect);
    g_SnoboPrimPtr = (u8*)(rect + 1);
}

u8* SnowDrawOutline(SnowPanel* panel, u8* prim, u_long* ot) {
    SnowOutline* line = (SnowOutline*)prim;

    SNOW_SET_TAG(line, 6);
    line->colorCode = panel->value | 0x4C000000;
    line->xy[0] = (panel->points[0].vy << 16) | (u16)panel->points[0].vx;
    line->xy[1] = (panel->points[1].vy << 16) | (u16)panel->points[1].vx;
    line->xy[2] = (panel->points[2].vy << 16) | (u16)panel->points[2].vx;
    line->xy[3] = (panel->points[3].vy << 16) | (u16)panel->points[3].vx;
    line->end = 0x55555555;
    addPrim(ot, line);
    return (u8*)(line + 1);
}

u8* SnowDrawDot(SnowPanel* panel, u8* prim, u_long* ot) {
    SnowDot* dot = (SnowDot*)prim;

    SNOW_SET_TAG(dot, 2);
    dot->colorCode = panel->value | 0x68000000;
    dot->xy = (panel->points[0].vy << 16) | (u16)panel->points[0].vx;
    addPrim(ot, dot);
    return (u8*)(dot + 1);
}
