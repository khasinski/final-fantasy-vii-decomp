//! PSYQ=3.3 CC1=2.6.3
// The pictures, models and animations of the effect seed, extracted from the disc.
#include <libgte.h>
#include "common.h"

s32 g_SeedSeedModel[] = {
#include "magic_seed/g_SeedSeedModel.inc"
};

s32 g_SeedSmallSeedModel[] = {
#include "magic_seed/g_SeedSmallSeedModel.inc"
};

u_long g_MagicSmallSeedTexture[] = {
#include "magic_seed/g_MagicSmallSeedTexture.inc"
};

u_long g_MagicSeedTexture[] = {
#include "magic_seed/g_MagicSeedTexture.inc"
};

u_long g_MagicPuffTexture[] = {
#include "magic_seed/g_MagicPuffTexture.inc"
};
