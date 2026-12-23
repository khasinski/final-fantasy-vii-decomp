//! PSYQ=3.3 CC1=2.6.3
// The descriptors and settings of the effect debaria, after its pictures and models.
#include "../magic/effect_data.h"
#include "../magic/debaria.h"

s16 g_MagicSineTable[1025] = {
#include "../magic/sine_quarter.h"
};
s16 g_MagicShardFade[SHARD_FRAMES] = {
    0x800, 0x400, 0, 0, 0, 0, 0, 0, 0, 0, 0x200, 0x200, 0x400, 0x600, 0x800, 0xA00, 0xC00, 0xE00,
};
// not used: a step after SHARD_FRAMES
s16 g_MagicUnusedShardFade = 0x1000;
