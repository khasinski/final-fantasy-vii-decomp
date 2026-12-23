//! PSYQ=3.3 CC1=2.6.3
// Descriptors and settings of the effect queig.
#include "../magic/effect_data.h"

extern s32 g_QueigRingModel[];
extern s32 g_QueigRingModel2[];
extern s32 g_QueigRingModel3[];
extern s32 g_QueigRingModel4[];

s16 g_MagicSineTable[1025] = {
#include "../magic/sine_quarter.h"
};
BattleSpriteDesc g_MagicDust = {
    -16, -32, 128, 128, 31, 31, 128, 128, 128, SPRITE_POLY, TPAGE(0, 1, 832, 0), getClut(128, 491),
};
MATRIX g_MagicDustMatrix = {{{0, 0, 0}, {0, 0, 0}, {0, 0, 0x1000}}, {0, 0, 0}};
s32* g_MagicRingModels[4] = {g_QueigRingModel, g_QueigRingModel2, g_QueigRingModel3, g_QueigRingModel4};
s16 g_MagicRingFramesAll[12] = {1, 2, 4, 5, 7, 8, 9, 11, 12, 15, 17, 19};
s16 g_MagicRingAnglesAll[12] = {0x100, 2600, 0x400, 1800, 3980, 1600, 3100, 500, 1100, 2400, 3800, 1900};
s16 g_MagicRingSizesAll[12] = {0x1000, 0xC00, 2400, 2900, 3600, 0x1000, 2200, 3800, 3000, 0x1000, 2800, 0x1000};
s16 g_MagicFlashFrames[7] = {5, 6, 7, 8, 9, 13, 15};
s16 g_MagicFlashX[7] = {-1400, -400, 900, -850, -550, 450, 1200};
s16 g_MagicFlashZ[7] = {1000, -1400, 800, -700, 600, 900, -950};
s16 g_MagicRingFrames[8] = {1, 3, 5, 8, 11, 13, 16, 18};
s16 g_MagicRingAngles[8] = {0x100, 3200, 0x400, 2200, 3980, 1600, 2680, 0x300};
s16 g_MagicRingSizes[8] = {0x1000, 0xC00, 0x1000, 2600, 3600, 0x1000, 2200, 3800};
