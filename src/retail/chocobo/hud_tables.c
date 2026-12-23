#include "chocobo_retail.h"

// Texture columns of 32 pixels for g_ChocoboPlaceSprites: by the animation of a running racer...
#if defined(RETAIL_PAL_FR) || defined(RETAIL_PAL_DE) || defined(RETAIL_PAL_ES) || defined(RETAIL_PAL_ES_REV1)
s32 g_ChocoboMoodFrames[NUM_CHOCOBO_ANIMS] = {0, 2, 3, 0, 0, 1};
#else
s32 g_ChocoboMoodFrames[NUM_CHOCOBO_ANIMS] = {5, 2, 3, 0, 0, 1};
#endif
// ... and by the place of one that has finished.
s32 g_ChocoboFinishFrames[NUM_CHOCOBO] = {3, 4, 0, 0, 0, 1};

SPRT g_ChocoboSkipSprites[2] = {
    {4 << 24, 0x80, 0x80, 0x80, 0x64, 15, 26, 0, 199, getClut(624, 243), 24, 24},
    {4 << 24, 0x80, 0x80, 0x80, 0x64, 53, 34, 24, 199, getClut(624, 244), 24, 24},
};

// The two signs stand below each other in the texture.
#define CONTROL_SIGN(top, clut)                                                                                        \
    {9 << 24, 0x80, 0x80, 0x80, 0x2C, 248, 170, 0, top, clut, 312, 170, 64, top, 8,                                    \
     248, 226, 0, (top) + 56, 0, 312, 226, 64, (top) + 56, 0}

POLY_FT4 g_ChocoboManualSign = CONTROL_SIGN(0, getClut(512, 128));
POLY_FT4 g_ChocoboAutoSign = CONTROL_SIGN(64, getClut(512, 129));

// The screen lines of the first to the last racer in the running order.
s32 g_ChocoboPlaceY[NUM_CHOCOBO] = {18, 26, 34, 34, 34, 34};
