//! PSYQ=3.3 CC1=2.6.3
// The pictures, models and animations of the effect seed, extracted from the disc.
#include <libgte.h>
#include "common.h"

s32 g_SeedSeedModel[] = {
#include "magic_seed/g_SeedSeedModel.inc"
};

s32 g_SeedSeedHalfModel[] = {
#include "magic_seed/g_SeedSeedHalfModel.inc"
};

u_long g_MagicPuffTexture[] = {
#include "magic_seed/g_MagicPuffTexture.inc"
};

u_long g_MagicSeedTexture[] = {
#include "magic_seed/g_MagicSeedTexture.inc"
};

u_long g_MagicSeedHalfTexture[] = {
#include "magic_seed/g_MagicSeedHalfTexture.inc"
};
