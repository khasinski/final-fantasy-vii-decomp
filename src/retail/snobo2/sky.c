//! PSYQ=3.6 CC1=2.6.3 COMM=true
#define SNOW_SECOND_COURSE
#include "../snobo/region.h"
#include "../snobo/camera.h"
#include <libgpu.h>

// Primitives written a word at a time.
typedef struct {
    /* 0x00 */ u32 tag;
    /* 0x04 */ u32 colorCode;
    /* 0x08 */ u32 xy;
    /* 0x0C */ u32 wh;
} SnowRect;

typedef struct {
    /* 0x00 */ u32 tag;
    /* 0x04 */ struct {
        u32 colorCode;
        u32 xy;
    } points[4];
} SnowGradient;

typedef struct {
    /* 0x00 */ s16 y;
    /* 0x02 */ s16 height;
    /* 0x04 */ s32 topColor;
    /* 0x08 */ s32 bottomColor;
} SnowSkyBand;

// The later releases have plain ground below the bands.
#ifndef SNOW_JAPAN
#define SNOW_SKY_GROUND
#endif

#define SNOW_SET_TAG(prim, words) (*(u32*)(prim) = (words) << 24)
#define SNOW_PAIR(x, y) (((y) << 16) | (u16)(x))
#define SNOW_SKY_OT 0xFFF
#define SNOW_SKY_BANDS 3
#define SNOW_FOG_COLOR 0x60F0A050
#define SNOW_LEFT -160
#define SNOW_RIGHT 160
#define SNOW_SEGMENT_FOG 2

// From the horizon up.
SnowSkyBand g_SnowSkyBands[SNOW_SKY_BANDS] = {
    {0, 32, 0x38E0E0E0, 0x38FFFFFF},
    {-80, 80, 0x38FECCAD, 0x38E0E0E0},
    {-144, 64, 0x38D75C0F, 0x38FECCAD},
};

// Fills the screen behind the course: a single color in the fog, otherwise bands that follow the pitch of the camera,
// with plain ground below them outside of Japan.
void SnowDrawSky(void) {
    u_long* ot = &g_SnowOt[SNOW_SKY_OT];
    u8* prim = g_SnowPrim;
    SnowSkyBand* band;
    s32 i;
#ifdef SNOW_SKY_GROUND
    s32 y;
    s32 bottom;
#else
    u32 top;
#endif
    s32 horizon;

    if (g_SnowCourse->flags[g_SnowSegment] & SNOW_SEGMENT_FOG) {
        SnowRect* rect = (SnowRect*)prim;

        SNOW_SET_TAG(rect, 3);
        rect->colorCode = SNOW_FOG_COLOR;
        rect->xy = SNOW_PAIR(-160, -120);
        rect->wh = SNOW_PAIR(320, 240);
        addPrim(ot, rect);
        g_SnowPrim = (u8*)(rect + 1);
        return;
    }
    horizon = -(g_SnowCamRig.rot.vx >> 2) + 0x20;
#ifdef RETAIL_JP_INT
    if (horizon > 24) {
        horizon = 24;
    }
#endif
    band = g_SnowSkyBands;
    for (i = SNOW_SKY_BANDS; --i != -1;) {
        SnowGradient* gradient = (SnowGradient*)prim;

        SNOW_SET_TAG(gradient, 8);
        gradient->points[0].colorCode = gradient->points[1].colorCode = band->topColor;
        gradient->points[2].colorCode = gradient->points[3].colorCode = band->bottomColor;
#ifdef SNOW_SKY_GROUND
        y = horizon + band->y;
        gradient->points[0].xy = SNOW_PAIR(SNOW_LEFT, y);
        gradient->points[1].xy = SNOW_PAIR(SNOW_RIGHT, y);
        bottom = y + band->height;
        gradient->points[2].xy = SNOW_PAIR(SNOW_LEFT, bottom);
        gradient->points[3].xy = SNOW_PAIR(SNOW_RIGHT, bottom);
#else
        top = (horizon + band->y) << 16;
        gradient->points[0].xy = top | (u16)SNOW_LEFT;
        gradient->points[1].xy = top | SNOW_RIGHT;
        top += band->height << 16;
        gradient->points[2].xy = top | (u16)SNOW_LEFT;
        gradient->points[3].xy = top | SNOW_RIGHT;
#endif
        addPrim(ot, gradient);
        prim = (u8*)(gradient + 1);
        band++;
    }
#ifdef SNOW_SKY_GROUND
    if (y >= -119) {
        SnowRect* rect = (SnowRect*)prim;

        SNOW_SET_TAG(rect, 3);
        rect->colorCode = 0x60D75C0F;
        rect->xy = SNOW_PAIR(-160, -120);
        rect->wh = SNOW_PAIR(320, -(y + 120));
        addPrim(ot, rect);
        prim = (u8*)(rect + 1);
    }
#endif
    g_SnowPrim = prim;
}
