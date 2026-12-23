//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include "region.h"
#include "run_time.h"
#include "snow.h"
#include <libgpu.h>

// Sprite written a word at a time.
typedef struct {
    /* 0x00 */ u32 tag;
    /* 0x04 */ u32 colorCode;
    /* 0x08 */ u32 xy;
    /* 0x0C */ u32 uvClut;
    /* 0x10 */ u32 wh;
} SnowSprite;

typedef struct {
    /* 0x00 */ u32 tag;
    /* 0x04 */ u32 colorCode;
    /* 0x08 */ u32 xy;
    /* 0x0C */ u32 wh;
} SnowShade;

#define SNOW_SPRITE_TAG 0x04000000
#define SNOW_SPRITE_RAW 0x65000000
#define SNOW_HUD_CLUT 0x78400000
#define SNOW_DIGIT_WIDTH 8
#define SNOW_DIGIT_HEIGHT 11
#define SNOW_PAIR(x, y) (((y) << 16) | ((x) & 0xFFFF))

// The PAL versions pass the whole size of a sprite, the others only its width.
// Their frames are longer too, so a pulse takes fewer of them.
#ifdef SNOW_PAL
#define SNOW_PULSE 16
#define SNOW_PULSE_SHIFT 2
#define SNOW_HUD_SIZE(width, height) SNOW_PAIR(width, height)
#define SNOW_SPRITE_SIZE(width) (width)
#else
#define SNOW_PULSE 32
#define SNOW_PULSE_SHIFT 1
#define SNOW_HUD_SIZE(width, height) (width)
#define SNOW_SPRITE_SIZE(width) SNOW_PAIR(width, SNOW_DIGIT_HEIGHT)
#endif

#ifdef SNOW_PAL
#define SNOW_SPEED_X 0x58
#else
#define SNOW_SPEED_X 0x5C
#endif

// Where the words are in the texture: the one before the time, the unit of the speed, the word before it and the sign of a paused run.
// The German word for speed is long and has a line of its own.
#if defined(RETAIL_PAL_DE)
#define SNOW_TIME_UV 0xB00
#define SNOW_TIME_WIDTH 31
#define SNOW_TIME_SHIFT 2
#define SNOW_UNIT_UV 0xB20
#define SNOW_SPEED_UV 0x1600
#define SNOW_SPEED_WIDTH 99
#define SNOW_SPEED_HEIGHT 9
#define SNOW_SPEED_LEFT 58
#define SNOW_SPEED_DROP SNOW_PAIR(0, 11)
#define SNOW_PAUSE_UV 0xB3E
#define SNOW_DIGIT_TYPE s16
#define SNOW_PAUSE_WIDTH 44
#define SNOW_PAUSE_HEIGHT 11
#elif defined(RETAIL_PAL_FR)
#define SNOW_TIME_UV 0xB00
#define SNOW_TIME_WIDTH 41
#define SNOW_TIME_SHIFT 11
#define SNOW_UNIT_UV 0x1600
#define SNOW_SPEED_UV 0xB2A
#define SNOW_SPEED_WIDTH 53
#define SNOW_SPEED_LEFT 73
#define SNOW_PAUSE_UV 0x161E
#define SNOW_PAUSE_WIDTH 44
#define SNOW_PAUSE_HEIGHT 11
#elif defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
#define SNOW_TIME_UV 0x1600
#define SNOW_TIME_WIDTH 45
#define SNOW_TIME_SHIFT 16
#define SNOW_UNIT_UV 0xB00
#define SNOW_SPEED_UV 0xB1E
#define SNOW_SPEED_WIDTH 69
#define SNOW_SPEED_LEFT 89
#define SNOW_PAUSE_UV 0x162E
#define SNOW_PAUSE_WIDTH 46
#define SNOW_PAUSE_HEIGHT 11
#else
#define SNOW_TIME_UV 0x60
#define SNOW_TIME_WIDTH 30
#define SNOW_TIME_SHIFT 0
#define SNOW_UNIT_UV 0xC00
#define SNOW_SPEED_UV 0xC20
#define SNOW_SPEED_WIDTH 36
#define SNOW_SPEED_LEFT 56
#define SNOW_PAUSE_UV 0xC44
#define SNOW_PAUSE_WIDTH 54
#define SNOW_PAUSE_HEIGHT 13
#endif
#ifndef SNOW_SPEED_HEIGHT
#define SNOW_SPEED_HEIGHT SNOW_DIGIT_HEIGHT
#define SNOW_SPEED_DROP 0
#define SNOW_DIGIT_TYPE s32
#endif

extern DR_MODE g_SnowHudMode;
extern u16 g_SnowFrameCounter;
extern u8 g_SnowTimerRunning;
extern u16 g_SnowSpeedDisplay;

// The digits of the time from the right, and before, between and after them the word and the two marks.
#define SNOW_TIME_DIGITS \
    s16 g_SnowDigitX[6] = { \
        SNOW_TIME_SHIFT + 86, SNOW_TIME_SHIFT + 78, SNOW_TIME_SHIFT + 64, \
        SNOW_TIME_SHIFT + 56, SNOW_TIME_SHIFT + 42, SNOW_TIME_SHIFT + 34, \
    }
#ifndef SNOW_PAL
SNOW_TIME_DIGITS;
#endif
u16 g_SnowSeparatorU[3] = {SNOW_TIME_UV, 0x50, 0x54};
s32 g_SnowSeparatorWidth[3] = {
    SNOW_PAIR(SNOW_TIME_WIDTH, SNOW_DIGIT_HEIGHT),
    SNOW_PAIR(4, SNOW_DIGIT_HEIGHT),
    SNOW_PAIR(6, SNOW_DIGIT_HEIGHT),
};
u16 g_SnowSeparatorX[3] = {0, SNOW_TIME_SHIFT + 51, SNOW_TIME_SHIFT + 72};
#ifdef SNOW_PAL
SNOW_TIME_DIGITS;
#endif

#ifdef SNOW_PAL
SnowTime SnowTickTimer(SnowTime time, s32 step); // the length of a frame
#else
SnowTime SnowTickTimer(SnowTime time);
#endif
void SnowDrawTimer(SnowTime time, s32 x, s32 y);
void SnowDrawSpeed(u16 speed, s32 x, s32 y);
void SnowDrawBalloons(void);
void SnowDrawHudSprite(u32* sprite, s32 u, s32 width, s32 xy);

void SnowDrawTimer(SnowTime time, s32 x, s32 y) {
    SnowSprite* sprite = (SnowSprite*)g_SnowPrim;
    s32 xy = SNOW_PAIR(x, y);
    s32 digits;
    DR_MODE* mode;
    s32 i;

    for (i = 0; i < 3; i++) {
        SnowDrawHudSprite((u32*)sprite++, g_SnowSeparatorU[i], g_SnowSeparatorWidth[i], xy + g_SnowSeparatorX[i]);
    }
    for (i = 0, digits = time.value >> 8; i < 6; i++, digits >>= 4) {
        SnowDrawHudSprite((u32*)sprite++, (digits & 0xF) * SNOW_DIGIT_WIDTH,
                          SNOW_HUD_SIZE(SNOW_DIGIT_WIDTH, SNOW_DIGIT_HEIGHT), xy + g_SnowDigitX[i]);
    }
    mode = (DR_MODE*)sprite;
    *mode = g_SnowHudMode;
    addPrim(&g_SnowOt[1], mode);
    g_SnowPrim = (u8*)(mode + 1);
}

// The timer calls this and the speed, which comes after it, has it inlined.
inline void SnowDrawHudSprite(u32* sprite, s32 u, s32 width, s32 xy) {
    sprite[0] = SNOW_SPRITE_TAG;
    sprite[1] = SNOW_SPRITE_RAW;
    sprite[2] = xy;
    u |= SNOW_HUD_CLUT;
    sprite[3] = u;
    sprite[4] = SNOW_SPRITE_SIZE(width);
    addPrim(&g_SnowOt[1], sprite);
}

void SnowDrawSpeed(u16 speed, s32 x, s32 y) {
    s32 xy = SNOW_PAIR(x, y);
    SnowSprite* sprite = (SnowSprite*)g_SnowPrim;
    DR_MODE* mode;
    u16 started = 0;
    s16 shift;
    SNOW_DIGIT_TYPE digit;

    for (shift = 8; shift > 0; shift -= 4) {
        digit = (speed >> shift) & 0xF;
        if (started || digit != 0) {
            SnowDrawHudSprite((u32*)sprite++, digit * SNOW_DIGIT_WIDTH,
                              SNOW_HUD_SIZE(SNOW_DIGIT_WIDTH, SNOW_DIGIT_HEIGHT), xy + SNOW_SPEED_DROP);
            started = 1;
        }
        xy += SNOW_DIGIT_WIDTH;
    }
    SnowDrawHudSprite((u32*)sprite++, (speed & 0xF) * SNOW_DIGIT_WIDTH,
                      SNOW_HUD_SIZE(SNOW_DIGIT_WIDTH, SNOW_DIGIT_HEIGHT), xy + SNOW_SPEED_DROP);
    SnowDrawHudSprite((u32*)sprite++, SNOW_UNIT_UV, SNOW_HUD_SIZE(30, SNOW_DIGIT_HEIGHT), xy + SNOW_SPEED_DROP + 10);
    SnowDrawHudSprite((u32*)sprite++, SNOW_SPEED_UV,
                      SNOW_HUD_SIZE(SNOW_SPEED_WIDTH, SNOW_SPEED_HEIGHT), xy - SNOW_SPEED_LEFT);
    mode = (DR_MODE*)sprite;
    *mode = g_SnowHudMode;
    addPrim(&g_SnowOt[1], mode);
    g_SnowPrim = (u8*)(mode + 1);
}

// A pulsing sign over the darkened screen.
void SnowDrawBalloons(void) {
    u32* prim = (u32*)g_SnowPrim;
    u8 level = g_SnowFrameCounter & (SNOW_PULSE - 1);

    if (level > SNOW_PULSE / 2) {
        level = SNOW_PULSE - level;
    }
    level <<= SNOW_PULSE_SHIFT;
    level += 0x40;

    prim[0] = SNOW_SPRITE_TAG;
    prim[1] = 0x64000000 | (level << 16) | (level << 8) | level;
    prim[2] = SNOW_PAIR(-(SNOW_PAUSE_WIDTH / 2), -(SNOW_PAUSE_HEIGHT / 2));
    prim[3] = SNOW_HUD_CLUT | SNOW_PAUSE_UV;
    prim[4] = SNOW_PAIR(SNOW_PAUSE_WIDTH, SNOW_PAUSE_HEIGHT);
    AddPrim(g_SnowOt, prim);
    prim += 5;
    prim[0] = 0x03000000;
    prim[1] = 0x62000000;
    prim[2] = SNOW_PAIR(-160, -120);
    prim[3] = SNOW_PAIR(320, 240);
    AddPrim(g_SnowOt, prim);
    prim += 4;
    *(DR_MODE*)prim = g_SnowHudMode;
    AddPrim(g_SnowOt, prim);
    prim += sizeof(DR_MODE) / sizeof(*prim);
    g_SnowPrim = (u8*)prim;
}

void SnowUpdateHud(void) {
#ifdef SNOW_PAL
    if (g_SnowRunActive && g_SnowTimerRunning) {
        g_SnowRunTime = SnowTickTimer(g_SnowRunTime, 0x200);
#else
    if (g_SnowRunActive) {
        if (g_SnowTimerRunning) {
            g_SnowRunTime = SnowTickTimer(g_SnowRunTime);
        }
#endif
        if (g_SnowFrameCounter & 1) {
            g_SnowSpeedDisplay = SnowToBcd((g_SnowRider.speed * 150) / 2048);
        }
    }
    SnowDrawTimer(g_SnowRunTime, -0x98, -0x60);
    SnowDrawSpeed(g_SnowSpeedDisplay, SNOW_SPEED_X, -0x60);
    if (g_SnowPaused) {
        SnowDrawBalloons();
    }
}
