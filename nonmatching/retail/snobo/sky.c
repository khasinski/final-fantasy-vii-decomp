//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include "region.h"
#include "camera.h"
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
    /* 0x04 */ u32 colorCode;
    /* 0x08 */ u32 xy;
    /* 0x0C */ u32 uvClut;
    /* 0x10 */ u32 wh;
} SnowSprite;

typedef struct {
    /* 0x00 */ u32 tag;
    /* 0x04 */ struct {
        u32 colorCode;
        u32 xy;
    } points[4];
} SnowGradient;

typedef struct {
    /* 0x00 */ u32 tag;
    /* 0x04 */ u32 mode;
} SnowDrawMode;

typedef struct {
    /* 0x00 */ s16 y;
    /* 0x02 */ s16 height;
    /* 0x04 */ s32 topColor;
    /* 0x08 */ s32 bottomColor;
} SnowSkyBand;

// The later releases have plain ground below the bands.
#ifdef SNOW_PAL
#define SNOW_SKY_GROUND
#endif

#define SNOW_SET_TAG(prim, words) (*(u32*)(prim) = (words) << 24)
#define SNOW_PAIR(x, y) (((y) << 16) | (u16)(x))
#define SNOW_SKY_OT 0xFFF
#define SNOW_SKY_BANDS 2
#define SNOW_FOG_COLOR 0x6006203C
#define SNOW_LEFT -160
#define SNOW_RIGHT 160
#define SNOW_SEGMENT_FOG 2

extern u8* g_SnoboPrimPtr;
extern u_long* g_SnoboOt;
extern SnowSkyBand g_SnowSkyBands[SNOW_SKY_BANDS];

#define SNOW_CLOUD_SIZE 64
// The older types of the graphics chip have the bit for dithering elsewhere.
#define SNOW_DITHER_MODE (GetGraphType() == 1 || GetGraphType() == 2 ? 0xE1000800 : 0xE1000200)

// Fills the screen behind the course: a single color in the fog, otherwise clouds that turn with the camera and bands
// that follow its pitch.
void SnowDrawSky(void) {
    u_long* ot = &g_SnoboOt[SNOW_SKY_OT];
    u8* prim = g_SnoboPrimPtr;
    SnowSkyBand* band;
    s32 i;
    s32 y;
#ifdef SNOW_SKY_GROUND
    s32 top;
    s32 bottom;
#else
    u32 top;
#endif
    s16 x;
    u8 u;
    s16 page;
    s16 scroll;
    u32 mode;

    if (g_SnowCourse->flags[g_SnowSegment] & SNOW_SEGMENT_FOG) {
        SnowRect* rect = (SnowRect*)prim;

        SNOW_SET_TAG(rect, 3);
        rect->colorCode = SNOW_FOG_COLOR;
        rect->xy = SNOW_PAIR(-160, -120);
        rect->wh = SNOW_PAIR(320, 240);
        addPrim(ot, rect);
        g_SnoboPrimPtr = (u8*)(rect + 1);
        return;
    }
    x = g_SnowCamRig.rot.vx;
    if (x >= 0x800) {
        x |= 0xF000;
    }
    y = -(x >> 2) - 0x40;
    scroll = (0x400 - (g_SnowCamRig.rot.vy >> 2)) & 0x3FF;
    u = scroll & 0xC0;
    page = scroll >> 8;
    x = -((scroll & 0x3F) + 160);
    while (1) {
        SnowSprite* cloud = (SnowSprite*)prim;

        SNOW_SET_TAG(cloud, 4);
        cloud->colorCode = 0x65000000;
        cloud->xy = SNOW_PAIR(x, y);
        cloud->uvClut = u | 0x78000000;
        cloud->wh = SNOW_PAIR(SNOW_CLOUD_SIZE, 96);
        addPrim(ot, cloud);
        prim = (u8*)(cloud + 1);
        setlen(prim, 1);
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
    y += 96;
    band = g_SnowSkyBands;
    for (i = SNOW_SKY_BANDS; --i != -1;) {
        SnowGradient* gradient = (SnowGradient*)prim;

        SNOW_SET_TAG(gradient, 8);
        gradient->points[0].colorCode = gradient->points[1].colorCode = band->topColor;
        gradient->points[2].colorCode = gradient->points[3].colorCode = band->bottomColor;
#ifdef SNOW_SKY_GROUND
        top = y + band->y;
        gradient->points[0].xy = SNOW_PAIR(SNOW_LEFT, top);
        gradient->points[1].xy = SNOW_PAIR(SNOW_RIGHT, top);
        bottom = top + band->height;
        gradient->points[2].xy = SNOW_PAIR(SNOW_LEFT, bottom);
        gradient->points[3].xy = SNOW_PAIR(SNOW_RIGHT, bottom);
#else
        top = (y + band->y) << 16;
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
    g_SnoboPrimPtr = prim;
}
