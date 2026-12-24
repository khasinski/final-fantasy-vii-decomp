//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "menu.h"
#include "menu_texts.h"
#include "../snobo/region.h"

// Where the pictures and characters of the menus are in the textures and on the screen, and the texts that change.

#define UV(u, v) (((v) << 8) | (u))
#define UV_CLUT(u, v, clut) (((clut) << 16) | UV(u, v))

// By the rank from SnowGetRank: those of a trial from the best one, then those for the points of a run.
// In the Japanese releases the last one of a trial is also the worst one of a run.
#define PICTURE(x, y, u, v, clut, w, h, page) \
    {SNOW_PAIR(x, y), UV_CLUT(u, v, clut), SNOW_PAIR(w, h), 0xE1000400 | (page)}
SnowPicture g_SnowRankPictures[] = {
#ifdef SNOW_JAPAN
    PICTURE(-136, 32, 0, 0, 0x7A00, 64, 64, 0x1A),
    PICTURE(-136, 32, 64, 0, 0x7A00, 64, 64, 0x1A),
    PICTURE(-136, 32, 128, 0, 0x7A00, 64, 64, 0x1A),
    PICTURE(-136, 32, 0, 128, 0x7A00, 64, 64, 0x1A),
    PICTURE(-136, 32, 64, 128, 0x7A00, 64, 64, 0x1A),
    PICTURE(-136, 32, 128, 64, 0x7A00, 64, 64, 0x1A),
    PICTURE(-136, 32, 128, 128, 0x7A00, 64, 64, 0x1A),
    PICTURE(-136, 32, 0, 64, 0x7A00, 64, 64, 0x1A),
    PICTURE(-136, 32, 64, 64, 0x7A00, 64, 64, 0x1A),
    PICTURE(-154, 14, 80, 0, 0x7A00, 100, 100, 0x1B),
    PICTURE(-144, 24, 0, 0, 0x7A00, 80, 80, 0x1B),
    PICTURE(-134, 34, 192, 0, 0x7A00, 60, 60, 0x1A),
    PICTURE(-144, 24, 0, 80, 0x7A00, 80, 80, 0x1B),
#else
    PICTURE(-148, 40, 96, 144, 0x7A00, 96, 48, 0x1A),
    PICTURE(-148, 40, 96, 96, 0x7A00, 96, 48, 0x1A),
    PICTURE(-148, 40, 96, 48, 0x7A00, 96, 48, 0x1A),
    PICTURE(-148, 40, 96, 0, 0x7A00, 96, 48, 0x1A),
    PICTURE(-148, 40, 0, 144, 0x7A00, 96, 48, 0x1A),
    PICTURE(-148, 40, 0, 96, 0x7A00, 96, 48, 0x1A),
    PICTURE(-148, 40, 0, 48, 0x7A00, 96, 48, 0x1A),
    PICTURE(-148, 40, 0, 0, 0x7A00, 96, 48, 0x1A),
    PICTURE(-159, 16, 92, 0, 0x7A01, 118, 97, 0x1B),
    PICTURE(-146, 28, 0, 0, 0x7A01, 92, 72, 0x1B),
    PICTURE(-144, 28, 0, 72, 0x7A01, 88, 73, 0x1B),
    PICTURE(-144, 28, 92, 97, 0x7A01, 88, 72, 0x1B),
#endif
};

#ifdef RETAIL_JP
#define PLACE(x, y, u, v, w, h) SNOW_PAIR(x, y), UV_CLUT(u, v, SNOW_MENU_CLUT), SNOW_PAIR(w, h)

// The digits of a time from the last one, and the label with the two separators.
s16 g_SnowDigitX[SNOW_TIME_DIGITS] = {94, 86, 78, 64, 56, 42, 34};
u16 g_SnowRunTimeUv[3] = {UV(96, 0), UV(80, 0), UV(84, 0)};
u32 g_SnowRunTimeWh[3] = {SNOW_PAIR(30, 11), SNOW_PAIR(4, 11), SNOW_PAIR(6, 11)};
u16 g_SnowTimeX[3] = {0, 51, 72};
u16 g_SnowBestTimeUv[3] = {UV(90, 118), UV(80, 118), UV(84, 118)};
u32 g_SnowBestTimeWh[3] = {SNOW_PAIR(30, 9), SNOW_PAIR(4, 9), SNOW_PAIR(6, 9)};

SnowMenuItem g_SnowFinishItems[2] = {
    {PLACE(-22, 48, 0, 48, 44, 12)},
    {PLACE(-22, 64, 0, 72, 34, 12)},
};
SnowMenuItem g_SnowRunItems[3] = {
    {PLACE(-27, -24, 0, 48, 44, 12)},
    {PLACE(-27, -8, 0, 60, 56, 12)},
    {PLACE(-27, 8, 0, 72, 34, 12)},
};
SnowMenuItem g_SnowTrialItems[4] = {
    {PLACE(-32, -32, 0, 84, 72, 12)},
    {PLACE(-32, -16, 0, 48, 44, 12)},
    {PLACE(-32, 0, 0, 60, 56, 12)},
    {PLACE(-32, 16, 0, 72, 34, 12)},
};
SnowMenuItem g_SnowGhostItems[3] = {
    {PLACE(-27, -24, 0, 96, 58, 12)},
    {PLACE(-27, -8, 60, 96, 56, 12)},
    {PLACE(-27, 8, 46, 84, 50, 12)},
};

// The name of every line, and the most points that it can have, which stand after its points.
u32 g_SnowScoreLabels[SNOW_SCORE_LINES][6] = {
    {PLACE(-73, -56, 0, 24, 56, 12), PLACE(22, -56, 104, 12, 24, 11)},
    {PLACE(-73, -42, 56, 24, 34, 11), PLACE(22, -42, 104, 12, 24, 11)},
    {PLACE(-73, -28, 0, 36, 46, 11), PLACE(22, -28, 104, 24, 24, 11)},
    {PLACE(-73, -10, 46, 36, 44, 11), PLACE(22, -10, 104, 48, 24, 11)},
    {PLACE(-73, 8, 56, 72, 66, 11), PLACE(22, 8, 104, 48, 24, 11)},
};
u8 g_SnowRecordDigitX[SNOW_TIME_DIGITS] = {60, 52, 44, 30, 22, 8, 0};
#else

// The times as text: characters from 0x10 are large digits, and '-' and 0x1F stand for a missing time.
u8 g_SnowRunTimeText[] = "\x20\x20\x1A\x20\x20\x1B\x20\x20\x20";
u8 g_SnowNoRunTimeText[] = "\x1F\x1F\x1A\x1F\x1F\x1B\x1F\x1F\x1F";
u8 g_SnowBestTimeText[] = "  '  \"   ";
u8 g_SnowNoBestTimeText[] = "--'--\"---";
// SnowDrawSpeed writes its digits into the first one, and SnowDrawRecords the letter of the course and the times into
// the next two.
u8 g_SnowSpeedText[] = TEXT_SPEED;
u8 g_SnowRecordTitle[] = TEXT_RECORD;
u8 g_SnowRecordText[] = "00'00\"000";
u8 g_SnowNoRecordText[] = "--'--\"---";

// The Y of the lines of the score.
s16 g_SnowScoreLines[SNOW_SCORE_LINES] = {-48, -36, -24, -8, 8};

#ifndef SNOW_PAL
// Left from the first release, which draws the records with it.
u8 g_SnowRecordDigitX[SNOW_TIME_DIGITS] = {60, 52, 44, 30, 22, 8, 0};
#endif

// The characters from 0x10 on. The European releases have accents from 0x28 on.
#define GLYPH(u, v, w, h) {UV_CLUT(u, v, SNOW_MENU_CLUT), SNOW_PAIR(w, h)}
#define NO_GLYPH GLYPH(0, 0, 0, 0)
SnowGlyph g_SnowGlyphs[] = {
    GLYPH(0, 0, 8, 11),     // large 0
    GLYPH(8, 0, 8, 11),     // large 1
    GLYPH(16, 0, 8, 11),    // large 2
    GLYPH(24, 0, 8, 11),    // large 3
    GLYPH(32, 0, 8, 11),    // large 4
    GLYPH(40, 0, 8, 11),    // large 5
    GLYPH(48, 0, 8, 11),    // large 6
    GLYPH(56, 0, 8, 11),    // large 7
    GLYPH(64, 0, 8, 11),    // large 8
    GLYPH(72, 0, 8, 11),    // large 9
    GLYPH(80, 0, 6, 5),     // minutes, for the large digits
    GLYPH(86, 0, 8, 5),     // seconds, for the large digits
#if defined(RETAIL_PAL_FR)
    GLYPH(0, 11, 41, 11),   // the word before the time
#elif defined(RETAIL_PAL_DE)
    GLYPH(0, 11, 31, 11),   // the word before the time
#elif defined(SNOW_SPANISH)
    GLYPH(0, 11, 45, 11),   // the word before the time
#else
    GLYPH(96, 0, 30, 11),   // the word before the time
#endif
#if defined(SNOW_TRANSLATED)
    GLYPH(98, 0, 30, 11),   // the unit of the speed
#else
    GLYPH(0, 11, 30, 11),   // the unit of the speed
#endif
    GLYPH(96, 11, 30, 9),   // the word before the best time
#if defined(SNOW_TRANSLATED)
    GLYPH(88, 40, 8, 7),    // no digit
#else
    GLYPH(72, 11, 8, 7),    // no digit
#endif
    NO_GLYPH,
    NO_GLYPH,
    GLYPH(102, 40, 8, 4),   // "
    GLYPH(82, 31, 18, 9),   // # is "100"
#if defined(RETAIL_PAL_FR)
    GLYPH(42, 11, 53, 11),  // the word before the speed
#elif defined(RETAIL_PAL_DE)
    NO_GLYPH,
#elif defined(SNOW_SPANISH)
    GLYPH(46, 11, 70, 11),  // the word before the speed
#elif defined(SNOW_PAL)
    GLYPH(30, 11, 36, 11),  // the word before the speed
#else
    GLYPH(30, 11, 38, 11),  // the word before the speed
#endif
    NO_GLYPH,
    NO_GLYPH,
    GLYPH(96, 40, 6, 4),    // '
#if defined(SNOW_PAL)
    GLYPH(110, 40, 6, 4),   // ( is an acute accent
    GLYPH(116, 40, 6, 4),   // ) is a grave accent
    GLYPH(122, 40, 6, 4),   // * is a circumflex
    GLYPH(110, 44, 6, 4),   // + is an umlaut
    GLYPH(122, 31, 4, 9),   // ,
#else
    NO_GLYPH,
    NO_GLYPH,
    NO_GLYPH,
    NO_GLYPH,
    NO_GLYPH,
#endif
#if defined(SNOW_TRANSLATED)
    GLYPH(88, 41, 8, 6),    // -
#elif defined(SNOW_PAL)
    GLYPH(88, 40, 8, 6),    // -
#else
    GLYPH(88, 40, 8, 9),    // -
#endif
    GLYPH(108, 31, 4, 9),   // .
    GLYPH(112, 31, 10, 9),  // /
    GLYPH(0, 40, 8, 9),     // 0
    GLYPH(8, 40, 8, 9),     // 1
    GLYPH(16, 40, 8, 9),    // 2
    GLYPH(24, 40, 8, 9),    // 3
    GLYPH(32, 40, 8, 9),    // 4
    GLYPH(40, 40, 8, 9),    // 5
    GLYPH(48, 40, 8, 9),    // 6
    GLYPH(56, 40, 8, 9),    // 7
    GLYPH(64, 40, 8, 9),    // 8
    GLYPH(72, 40, 8, 9),    // 9
    NO_GLYPH,
    NO_GLYPH,
    NO_GLYPH,
    NO_GLYPH,
    GLYPH(80, 40, 7, 9),    // >
    GLYPH(100, 31, 8, 9),   // ?
    GLYPH(120, 31, 8, 0),   // @ is a blank as wide as a digit
    GLYPH(0, 22, 8, 9),     // A
    GLYPH(8, 22, 8, 9),     // B
    GLYPH(16, 22, 8, 9),    // C
    GLYPH(24, 22, 8, 9),    // D
    GLYPH(32, 22, 7, 9),    // E
    GLYPH(39, 22, 7, 9),    // F
    GLYPH(46, 22, 8, 9),    // G
    GLYPH(54, 22, 8, 9),    // H
    GLYPH(62, 22, 6, 9),    // I
    GLYPH(68, 22, 8, 9),    // J
    GLYPH(76, 22, 8, 9),    // K
    GLYPH(84, 22, 7, 9),    // L
    GLYPH(92, 22, 9, 9),    // M
    GLYPH(102, 22, 8, 9),   // N
    GLYPH(110, 22, 8, 9),   // O
    GLYPH(118, 22, 8, 9),   // P
    GLYPH(0, 31, 8, 9),     // Q
    GLYPH(8, 31, 8, 9),     // R
    GLYPH(16, 31, 8, 9),    // S
    GLYPH(24, 31, 8, 9),    // T
    GLYPH(32, 31, 8, 9),    // U
    GLYPH(40, 31, 8, 9),    // V
    GLYPH(48, 31, 9, 9),    // W
    GLYPH(58, 31, 8, 9),    // X
    GLYPH(66, 31, 8, 9),    // Y
    GLYPH(74, 31, 8, 9),    // Z
};
#endif
