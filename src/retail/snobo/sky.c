//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "region.h"
#include "camera.h"
#include "prims.h"

typedef struct {
    /* 0x00 */ s16 y;
    /* 0x02 */ s16 height;
    /* 0x04 */ s32 topColor;
    /* 0x08 */ s32 bottomColor;
} SnowSkyBand;

// The second course has no clouds. The later releases have plain ground below the bands.
#ifdef SNOW_SECOND_COURSE
#define SNOW_SKY_BANDS 3
#define SNOW_FOG_COLOR 0x60F0A050
#ifndef SNOW_JAPAN
#define SNOW_SKY_GROUND
#endif
#else
#define SNOW_SKY_CLOUDS
#define SNOW_SKY_BANDS 2
#define SNOW_FOG_COLOR 0x6006203C
#ifdef SNOW_PAL
#define SNOW_SKY_GROUND
#endif
#endif

#define SNOW_SKY_OT 0xFFF
#define SNOW_LEFT -160
#define SNOW_RIGHT 160
#define SNOW_CLOUD_SIZE 64
#define SNOW_CLOUD_HEIGHT 96

// Extends the sign of an angle of 12 bits. The original was probably a macro as well: the register of the angle
// agrees only when the test has a block of its own.
#define SNOW_SIGN_ANGLE(angle)                                                                                         \
    do {                                                                                                               \
        if ((angle) >= 0x800) {                                                                                        \
            (angle) |= 0xF000;                                                                                         \
        }                                                                                                              \
    } while (0)

// From the horizon up.
SnowSkyBand g_SnowSkyBands[SNOW_SKY_BANDS] = {
#ifdef SNOW_SECOND_COURSE
    {0, 32, 0x38E0E0E0, 0x38FFFFFF},
#endif
    {-80, 80, 0x38FECCAD, 0x38E0E0E0},
    {-144, 64, 0x38D75C0F, 0x38FECCAD},
};

// Fills the screen behind the course: a single color in the fog, otherwise bands that follow the pitch of the camera.
// On the first course clouds above them turn with the camera.
void SnowDrawSky(void) {
    u_long* ot = &g_SnowOt[SNOW_SKY_OT];
    u8* prim = g_SnowPrim;
    SnowSkyBand* band;
    s32 i;
    s32 horizon;
#ifdef SNOW_SKY_GROUND
    s32 top;
    s32 bottom;
#else
    u32 top;
#endif
#ifdef SNOW_SKY_CLOUDS
    s16 x;
    u8 u;
    s16 page;
    s16 scroll;
#endif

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
#ifdef SNOW_SKY_CLOUDS
    x = g_SnowCamRig.rot.vx;
    SNOW_SIGN_ANGLE(x);
    horizon = -(x >> 2) - 0x40;
    scroll = (0x400 - (g_SnowCamRig.rot.vy >> 2)) & 0x3FF;
    u = scroll & 0xC0;
    page = scroll >> 8;
    x = -((scroll & 0x3F) + 160);
    while (1) {
        SnowSprite* cloud = (SnowSprite*)prim;

        SNOW_SET_TAG(cloud, 4);
        cloud->colorCode = 0x65000000;
        cloud->xy = SNOW_PAIR(x, horizon);
        cloud->uvClut = u | 0x78000000;
        cloud->wh = SNOW_PAIR(SNOW_CLOUD_SIZE, SNOW_CLOUD_HEIGHT);
        addPrim(ot, cloud);
        prim = (u8*)(cloud + 1);
        setlen(prim, 1);
        // The older types of the graphics chip have the bit for dithering elsewhere.
        if (GetGraphType() == 1 || GetGraphType() == 2) {
            ((SnowDrawMode*)prim)->mode = 0xE1000800 | (page + 5);
        } else {
            ((SnowDrawMode*)prim)->mode = 0xE1000200 | (page + 5);
        }
        addPrim(ot, prim);
        prim += sizeof(SnowDrawMode);
        x += SNOW_CLOUD_SIZE;
        if (x >= 160) {
            break;
        }
        u += SNOW_CLOUD_SIZE;
        if (!u) {
            page = (page + 1) & 3;
        }
    }
    horizon += SNOW_CLOUD_HEIGHT;
#else
    horizon = -(g_SnowCamRig.rot.vx >> 2) + 0x20;
#ifdef RETAIL_JP_INT
    if (horizon > 24) {
        horizon = 24;
    }
#endif
#endif
    band = g_SnowSkyBands;
    for (i = SNOW_SKY_BANDS; --i != -1;) {
        SnowGradient* gradient = (SnowGradient*)prim;

        SNOW_SET_TAG(gradient, 8);
        gradient->points[0].colorCode = gradient->points[1].colorCode = band->topColor;
        gradient->points[2].colorCode = gradient->points[3].colorCode = band->bottomColor;
#ifdef SNOW_SKY_GROUND
        top = horizon + band->y;
        gradient->points[0].xy = SNOW_PAIR(SNOW_LEFT, top);
        gradient->points[1].xy = SNOW_PAIR(SNOW_RIGHT, top);
        bottom = top + band->height;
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
    if (top >= -119) {
        SnowRect* rect = (SnowRect*)prim;

        SNOW_SET_TAG(rect, 3);
        rect->colorCode = 0x60D75C0F;
        rect->xy = SNOW_PAIR(-160, -120);
        rect->wh = SNOW_PAIR(320, -(top + 120));
        addPrim(ot, rect);
        prim = (u8*)(rect + 1);
    }
#endif
    g_SnowPrim = prim;
}
