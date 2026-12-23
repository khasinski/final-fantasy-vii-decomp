//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "menu.h"

// The first release has its texts as pictures.
typedef struct {
    /* 0x00 */ u32 xy;
    /* 0x04 */ u32 uvClut;
    /* 0x08 */ u32 wh;
} SnowMenuItem;

#define SNOW_TIME_DIGITS 7
#define SNOW_DIGIT_SIZE 0x000B0008
#define SNOW_SMALL_DIGIT_SIZE 0x00090008
#define SNOW_CLUT 0x78400000
#define SNOW_CURSOR 0x78402478
#define SNOW_ITEM_COLOR 0x505050
#define SNOW_SCORE_COLOR 0x808080
#define SNOW_RECORD_COLOR 0x707070

extern s16 g_SnowDigitX[SNOW_TIME_DIGITS];
extern u16 g_SnowRunTimeUv[3];
extern u32 g_SnowRunTimeWh[3];
extern u16 g_SnowTimeX[3];
extern u16 g_SnowBestTimeUv[3];
extern u32 g_SnowBestTimeWh[3];
extern SnowMenuItem g_SnowFinishItems[2];
extern SnowMenuItem g_SnowModeItems[3];
extern SnowMenuItem g_SnowCourseItems[4];
extern SnowMenuItem g_SnowTrialItems[3];
extern SnowPicture g_SnowCoursePictures[];
extern u32 g_SnowScoreLabels[SNOW_LINES][6]; // two pictures each
extern u8 g_SnowRecordDigitX[SNOW_TIME_DIGITS];

u16 SnowToDecimal(u16 value);
void SnowDrawSprite(SnowSprite* sprite, u32 uv, u32 wh, u32 xy);
void SnowDrawPicture(u32 color, u32 xy, u32 uvClut, u32 wh);
void SnowDrawPictureAlone(u32 color, u32 xy, u32 uvClut, u32 wh);
void SnowDrawScoreLine(u_long* ot, u32* pictures, s32 points, u32 color);

// Takes the text mode after the pictures.
#define SNOW_END_TEXT(prim, ot)                                                                                        \
    *(SnowTextMode*)(prim) = g_SnowTextMode;                                                                           \
    addPrim(ot, prim);                                                                                                 \
    g_SnoboPrimPtr = (u8*)((SnowTextMode*)(prim) + 1)

void SnowDrawTimes(u32 time, s16 x, s16 y) {
    SnowSprite* sprite = (SnowSprite*)g_SnoboPrimPtr;
    s32 xy;
    s32 i;
    s32 digits;
    s32 course;

    xy = SNOW_PAIR(x, y);
    for (i = 0; i < 3; i++) {
        SnowDrawSprite(sprite++, g_SnowRunTimeUv[i], g_SnowRunTimeWh[i], xy + g_SnowTimeX[i]);
    }
    if (g_Snow2CourseIdx) {
        for (i = 0, digits = time >> 4; i < SNOW_TIME_DIGITS; i++, digits >>= 4) {
            SnowDrawSprite(sprite++, (digits & 0xF) * 8, SNOW_DIGIT_SIZE, xy + g_SnowDigitX[i]);
        }
    } else {
        for (i = 0; i < SNOW_TIME_DIGITS; i++) {
            SnowDrawSprite(sprite++, 0x2470, SNOW_DIGIT_SIZE, xy + g_SnowDigitX[i]);
        }
    }
    xy = ((y << 16) + (14 << 16)) | (u16)x;
    for (i = 0; i < 3; i++) {
        SnowDrawSprite(sprite++, g_SnowBestTimeUv[i], g_SnowBestTimeWh[i], xy + g_SnowTimeX[i]);
    }
    if ((course = g_Snow2CourseIdx) && (digits = g_SnowBestTimes[--course] >> 4)) {
        for (i = 0; i < SNOW_TIME_DIGITS; i++, digits >>= 4) {
            SnowDrawSprite(sprite++, (digits & 0xF) * 8 | 0x7600, SNOW_SMALL_DIGIT_SIZE, xy + g_SnowDigitX[i]);
        }
    } else {
        for (i = 0; i < SNOW_TIME_DIGITS; i++) {
            SnowDrawSprite(sprite++, 0x7678, SNOW_SMALL_DIGIT_SIZE, xy + g_SnowDigitX[i]);
        }
    }
    SNOW_END_TEXT(sprite, &g_SnoboOt[1]);
}

void SnowDrawSprite(SnowSprite* sprite, u32 uv, u32 wh, u32 xy) {
    SNOW_SET_TAG(sprite, 4);
    sprite->colorCode = 0x65000000;
    sprite->uvClut = uv | SNOW_CLUT;
    sprite->wh = wh;
    sprite->xy = xy;
    addPrim(&g_SnoboOt[1], sprite);
}

// Three packed digits without the leading zeros, between the two parts of the label.
static inline void SnowPutDigit(SnowSprite* prim, u32 xy, u32 wh, u16 uv) {
    SNOW_SET_TAG(prim, 4);
    prim->colorCode = 0x65000000;
    prim->xy = xy;
    prim->uvClut = uv | SNOW_CLUT;
    prim->wh = wh;
    addPrim(&g_SnoboOt[1], prim);
}

void SnowDrawSpeed(u16 speed, s32 x, s32 y) {
    SnowSprite* sprite = (SnowSprite*)g_SnoboPrimPtr;
    s32 xy;
    s16 shift;
    u16 started;
    s32 digit;

    xy = SNOW_PAIR(x, y);
    SnowPutDigit(sprite++, xy, 0x000B0026, 0xC40);
    xy += 38;
    started = 0;
    for (shift = 8; shift > 0; shift -= 4) {
        digit = (speed >> shift) & 0xF;
        if (started || digit) {
            SnowPutDigit(sprite++, xy, SNOW_DIGIT_SIZE, digit * 8);
            started = 1;
        }
        xy += 8;
    }
    SnowPutDigit(sprite++, xy, SNOW_DIGIT_SIZE, (speed & 0xF) * 8);
    SnowPutDigit(sprite++, xy + 10, 0x000B001E, 0xC00);
    SNOW_END_TEXT(sprite, &g_SnoboOt[1]);
}

static inline void SnowDrawItems(SnowMenuItem* items, s32 count, s16 choice, u32 chosen) {
    SnowMenuItem* item;
    s32 i;
    u32 color;

    for (i = 0, item = items; i < count; i++, item++) {
        color = SNOW_ITEM_COLOR;
        if (i == choice) {
            color = chosen;
        }
        SnowDrawPicture(color, item->xy, item->uvClut, item->wh);
    }
}

#define SNOW_DRAW_MENU_PANEL(left, top, w, h)                                                                          \
    SNOW_PANEL->x = left;                                                                                              \
    SNOW_PANEL->y = top;                                                                                               \
    SNOW_PANEL->width = w;                                                                                             \
    SNOW_PANEL->height = h;                                                                                            \
    SnowDrawPanel(SNOW_PANEL, 0x100, &g_SnoboOt[1])

void SnowDrawFinishMenu(s16 choice) {
    u32 level;

    level = g_SnowFrameCounter & 0x1F;
    if (level > 16) {
        level = 32 - level;
    }
    level = level * 2 + 0x60;
    level = SNOW_GREY(level);
    SnowDrawItems(g_SnowFinishItems, LEN(g_SnowFinishItems), choice, level);
    SnowDrawPicture(level, SNOW_PAIR(-32, choice * 16 + 48), SNOW_CURSOR, SNOW_DIGIT_SIZE);
    SNOW_DRAW_MENU_PANEL(-38, 42, 76, 40);
}

void SnowDrawModeMenu(s16 choice) {
    u32 level;

    level = g_SnowFrameCounter & 0xF;
    if (level > 8) {
        level = 16 - level;
    }
    level = level * 4 + 0x60;
    level = SNOW_GREY(level);
    SnowDrawItems(g_SnowModeItems, LEN(g_SnowModeItems), choice, level);
    SnowDrawPicture(level, SNOW_PAIR(-37, choice * 16 - 23), SNOW_CURSOR, SNOW_DIGIT_SIZE);
    SNOW_DRAW_MENU_PANEL(-43, -30, 86, 56);
}

void SnowDrawCourseMenu(s16 choice) {
    u32 level;

    level = g_SnowFrameCounter & 0xF;
    if (level > 8) {
        level = 16 - level;
    }
    level = level * 4 + 0x60;
    level = SNOW_GREY(level);
    SnowDrawItems(g_SnowCourseItems, LEN(g_SnowCourseItems), choice, level);
    SnowDrawPicture(level, SNOW_PAIR(-42, choice * 16 - 31), SNOW_CURSOR, SNOW_DIGIT_SIZE);
    SNOW_DRAW_MENU_PANEL(-48, -38, 96, 72);
}

void SnowDrawTrialMenu(s16 choice) {
    u32 level;

    level = g_SnowFrameCounter & 0xF;
    if (level > 8) {
        level = 16 - level;
    }
    level = level * 4 + 0x60;
    level = SNOW_GREY(level);
    SnowDrawItems(g_SnowTrialItems, LEN(g_SnowTrialItems), choice, level);
    SnowDrawPicture(level, SNOW_PAIR(-37, choice * 16 - 23), SNOW_CURSOR, SNOW_DIGIT_SIZE);
    SNOW_DRAW_MENU_PANEL(-43, -30, 86, 56);
}

// A sign and the mode that takes it from its texture page. The signs get lighter and darker again every 16 frames.
#define SNOW_DRAW_SIGN(level, position, texture, size)                                                                 \
    level = SNOW_GREY(level);                                                                                          \
    sprite = (SnowSprite*)g_SnoboPrimPtr;                                                                              \
    SNOW_SET_TAG(sprite, 4);                                                                                           \
    sprite->colorCode = level | 0x66000000;                                                                            \
    sprite->xy = position;                                                                                             \
    sprite->uvClut = texture;                                                                                          \
    sprite->wh = size;                                                                                                 \
    addPrim(&g_SnoboOt[1], sprite);                                                                                    \
    sprite++;                                                                                                          \
    SNOW_SET_TAG(sprite, 1);                                                                                           \
    ((SnowDrawMode*)sprite)->mode = 0xE1000498;                                                                        \
    addPrim(&g_SnoboOt[1], sprite);                                                                                    \
    g_SnoboPrimPtr = (u8*)((SnowDrawMode*)sprite + 1)

void SnowDrawBonusRing(u32 frame) {
    SnowSprite* sprite;
    u32 level = frame & 0xF;

    if (level > 8) {
        level = 16 - level;
    }
    level = level * 16 + 0x40;
    SNOW_DRAW_SIGN(level, 0xFFC8FFA2, 0x79C00000, 0x003100BC);
}

void Snow2DrawBannerB(u32 frame) {
    SnowSprite* sprite;
    u32 level = frame & 0xF;

    if (level > 8) {
        level = 16 - level;
    }
    level = level * 16 + 0x40;
    SNOW_DRAW_SIGN(level, 0xFFCBFF92, 0x79C03200, 0x004A00E6);
}

void SnowDrawBonusStars(u32 frame) {
    SnowSprite* sprite;
    u32 level = frame & 0xF;

    if (level > 8) {
        level = 16 - level;
    }
    level = level * 16 + 0x40;
    SNOW_DRAW_SIGN(level, 0xFFC6FFA6, 0x7A408000, 0x002400B4);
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
    addPrim(&g_SnoboOt[1], sprite);
    sprite++;
    SNOW_SET_TAG(sprite, 1);
    ((SnowDrawMode*)sprite)->mode = picture->mode;
    addPrim(&g_SnoboOt[1], sprite);
    g_SnoboPrimPtr = (u8*)((SnowDrawMode*)sprite + 1);
}

// Darkens the whole screen.
void SnowDrawShade(u_long* ot) {
    SnowRect* rect = (SnowRect*)g_SnoboPrimPtr;

    SNOW_SET_TAG(rect, 3);
    rect->colorCode = 0x62000000;
    rect->xy = SNOW_PAIR(-160, -120);
    rect->wh = SNOW_PAIR(320, 240);
    addPrim(ot, rect);
    rect++;
    *(SnowTextMode*)rect = g_SnowTextMode;
    addPrim(ot, rect);
    rect = (SnowRect*)((SnowTextMode*)rect + 1);
    g_SnoboPrimPtr = (u8*)rect;
}

// The points of the run. The lines appear one after the other.
void SnowDrawScore(SnowPanel* panel, s32 frame, u_long* ot) {
    s32 scale;

    if (frame >= 16) {
        panel->value = ((frame - 16) >> 4) + 1;
        if (panel->value > SNOW_LINES) {
            panel->value = SNOW_LINES;
        }
        for (panel->color = 0; panel->color < panel->value; panel->color++) {
            SnowDrawScoreLine(ot, g_SnowScoreLabels[panel->color],
                              panel->color == SNOW_BEST_LINE ? g_SnowBestScores[g_Snow2CourseIdx - 1]
                                                             : g_SnowScore[panel->color],
                              SNOW_SCORE_COLOR);
        }
    }
    scale = frame << 4;
    panel->x = -79;
    panel->y = -62;
    panel->width = 159;
    panel->height = 86;
    if (scale > 0x100) {
        scale = 0x100;
    }
    if (scale) {
        SnowDrawPanel(panel, scale, ot);
    }
    {
        SnowTextMode* mode = (SnowTextMode*)g_SnoboPrimPtr;

        SNOW_END_TEXT(mode, ot);
    }
}

typedef union {
    u32 word;
    DVECTOR point;
} SnowScreenXY;

void SnowDrawScoreLine(u_long* ot, u32* pictures, s32 points, u32 color) {
    SnowSprite* sprite;
    s32 i;
    u32 digit;
    SnowScreenXY xy;
    u8 leading;

    sprite = (SnowSprite*)g_SnoboPrimPtr;
    color |= 0x64000000;
    for (i = 0; i < 4; i += 3) {
        SNOW_SET_TAG(sprite, 4);
        sprite->colorCode = color;
        sprite->xy = pictures[i];
        sprite->uvClut = pictures[i + 1];
        sprite->wh = pictures[i + 2];
        addPrim(ot, sprite);
        sprite++;
    }
    points = SnowToDecimal(points);
    leading = 1;
    xy.word = pictures[0];
    xy.point.vx += 70;
    for (i = 8; i >= 0; i -= 4, xy.point.vx += 8) {
        digit = ((u32)points >> i) & 0xF;
        if (digit || !leading || i == 0) {
            SNOW_SET_TAG(sprite, 4);
            sprite->colorCode = color;
            sprite->xy = xy.word;
            sprite->uvClut = (digit * 8 + 0x80) | SNOW_CLUT;
            sprite->wh = SNOW_DIGIT_SIZE;
            addPrim(ot, sprite);
            sprite++;
            leading = 0;
        }
    }
    xy.word = pictures[0];
    xy.point.vx += 121;
    SNOW_SET_TAG(sprite, 4);
    sprite->colorCode = color;
    sprite->xy = xy.word;
    sprite->uvClut = SNOW_CLUT | 0xC20;
    sprite->wh = 0x000B001A;
    addPrim(ot, sprite);
    g_SnoboPrimPtr = (u8*)(sprite + 1);
}

void SnowDrawPicture(u32 color, u32 xy, u32 uvClut, u32 wh) {
    SnowSprite* sprite = (SnowSprite*)g_SnoboPrimPtr;

    SNOW_SET_TAG(sprite, 4);
    sprite->colorCode = color | 0x64000000;
    sprite->xy = xy;
    sprite->uvClut = uvClut;
    sprite->wh = wh;
    addPrim(&g_SnoboOt[1], sprite);
    sprite++;
    *(SnowTextMode*)sprite = g_SnowTextMode;
    addPrim(&g_SnoboOt[1], sprite);
    sprite = (SnowSprite*)((SnowTextMode*)sprite + 1);
    g_SnoboPrimPtr = (u8*)sprite;
}

// The five best times of a course. The new one pulses.
void SnowDrawRecords(s32 course, s32 newRank, s32 frame) {
    s32 lines;
    s32 i;
    s32 j;
    s32 level;
    u32 color;
    u32 y;
    u32 digits;
    s32 row;

    lines = (frame - 16) >> 2;
    if (lines > SNOW_LINES) {
        lines = SNOW_LINES;
    }
    if (lines > 0) {
        level = g_SnowFrameCounter & 0x1F;
        if (level > 16) {
            level = 32 - level;
        }
        level = level * 2 + 0x60;
        level = SNOW_GREY(level);
        SnowDrawPictureAlone(SNOW_RECORD_COLOR, SNOW_PAIR(-50, -58), SNOW_CLUT | 0xC80, 0x0009002A);
        SnowDrawPictureAlone(SNOW_RECORD_COLOR, SNOW_PAIR(-4, -58), (course * 8 + 212) | (SNOW_CLUT | 0xC00),
                             SNOW_SMALL_DIGIT_SIZE);
        SnowDrawPictureAlone(SNOW_RECORD_COLOR, SNOW_PAIR(8, -58), SNOW_CLUT | 0xCAA, 0x0009002A);
        for (i = 0; i < lines; i++) {
            y = (i * 14 - 42) << 16;
            color = SNOW_RECORD_COLOR;
            row = course * sizeof(g_SnowRecords[0]); // counted in bytes to stay out of the index
            digits = *(u32*)((u8*)&g_SnowRecords[0][i] + row) >> 4;
            if (i == newRank) {
                color = level;
            }
            if (digits) {
                for (j = 0; j < SNOW_TIME_DIGITS; j++, digits >>= 4) {
                    SnowDrawPictureAlone(color, y | (u16)(g_SnowRecordDigitX[j] - 18),
                                         (digits & 0xF) * 8 | (SNOW_CLUT | 0x7600), SNOW_SMALL_DIGIT_SIZE);
                }
            } else {
                for (j = 0; j < SNOW_TIME_DIGITS; j++) {
                    SnowDrawPictureAlone(color, y | (u16)(g_SnowRecordDigitX[j] - 18), SNOW_CLUT | 0x7678,
                                         SNOW_SMALL_DIGIT_SIZE);
                }
            }
            SnowDrawPictureAlone(color, y | (u16)-50, (i * 24 + 0x80) | (SNOW_CLUT | 0x1500), 0x00090018);
            SnowDrawPictureAlone(color, y | (u16)-2, SNOW_CLUT | 0x7650, 0x00090004);
            SnowDrawPictureAlone(color, y | 20, SNOW_CLUT | 0x7654, 0x00090006);
        }
    }
    SNOW_PANEL->x = -60;
    SNOW_PANEL->y = -64;
    SNOW_PANEL->width = 120;
    SNOW_PANEL->height = 92;
    i = frame << 4;
    if (i > 0x100) {
        i = 0x100;
    }
    if (i) {
        SnowDrawPanel(SNOW_PANEL, i, &g_SnoboOt[1]);
    }
    {
        SnowTextMode* mode = (SnowTextMode*)g_SnoboPrimPtr;

        SNOW_END_TEXT(mode, &g_SnoboOt[1]);
    }
}

void SnowDrawPictureAlone(u32 color, u32 xy, u32 uvClut, u32 wh) {
    SnowSprite* sprite = (SnowSprite*)g_SnoboPrimPtr;

    SNOW_SET_TAG(sprite, 4);
    sprite->colorCode = color | 0x64000000;
    sprite->xy = xy;
    sprite->uvClut = uvClut;
    sprite->wh = wh;
    addPrim(&g_SnoboOt[1], sprite);
    g_SnoboPrimPtr = (u8*)(sprite + 1);
}
