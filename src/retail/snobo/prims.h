#ifndef RETAIL_SNOW_PRIMS_H
#define RETAIL_SNOW_PRIMS_H

#include <common.h>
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

extern DR_MODE g_SnowHudMode;

#define SNOW_SET_TAG(prim, words) (*(u32*)(prim) = (words) << 24)
#define SNOW_PAIR(x, y) (((y) << 16) | (u16)(x))

#endif
