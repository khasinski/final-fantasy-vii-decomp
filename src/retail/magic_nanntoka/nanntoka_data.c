//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect nanntoka, after its pictures and models.
#include "../magic/effect_data.h"
#include "../magic/nanntoka.h"

#define BAND_END(u, v, attribute) ((u) | (v) << 8 | (attribute) << 16)

extern s32 g_NanntokaRockModel1[];
extern s32 g_NanntokaRockModel2[];
extern s32 g_NanntokaRockModel3[];

// The first picture line of each of the ten frames
MagicBandTexture g_MagicBandTextures[10] = {
    {BAND_END(0, 128, getClut(128, 482)), BAND_END(127, 128, TPAGE(0, 1, 832, 0))},
    {BAND_END(128, 128, getClut(128, 482)), BAND_END(255, 128, TPAGE(0, 1, 832, 0))},
    {BAND_END(0, 0, getClut(128, 482)), BAND_END(127, 0, TPAGE(0, 1, 896, 0))},
    {BAND_END(128, 0, getClut(128, 482)), BAND_END(255, 0, TPAGE(0, 1, 896, 0))},
    {BAND_END(0, 128, getClut(128, 482)), BAND_END(127, 128, TPAGE(0, 1, 896, 0))},
    {BAND_END(128, 128, getClut(128, 482)), BAND_END(255, 128, TPAGE(0, 1, 896, 0))},
    {BAND_END(0, 0, getClut(128, 482)), BAND_END(127, 0, TPAGE(0, 1, 960, 0))},
    {BAND_END(128, 0, getClut(128, 482)), BAND_END(255, 0, TPAGE(0, 1, 960, 0))},
    {BAND_END(0, 128, getClut(128, 482)), BAND_END(127, 128, TPAGE(0, 1, 960, 0))},
    {BAND_END(128, 128, getClut(128, 482)), BAND_END(255, 128, TPAGE(0, 1, 960, 0))},
};
s32* g_MagicRockModels[3] = {g_NanntokaRockModel1, g_NanntokaRockModel2, g_NanntokaRockModel3};
