//! PSYQ=3.3 CC1=2.6.3
// The pictures, models and animations of the effect meikyo, extracted from the disc.
#include <libgte.h>
#include "common.h"

u_long g_MagicTexture[] = {
#include "magic_meikyo/g_MagicTexture.inc"
};

s32 g_MagicWaterSphereModel[] = {
#include "magic_meikyo/g_MagicWaterSphereModel.inc"
};

s32 g_MagicWaterDiscModel[] = {
#include "magic_meikyo/g_MagicWaterDiscModel.inc"
};

s32 g_MagicEntryData[] = {
#include "magic_meikyo/g_MagicEntryData.inc"
};
