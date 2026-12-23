//! PSYQ=3.3 CC1=2.6.3
// The pictures, models and animations of the effect meikyo, extracted from the disc.
#include <libgte.h>
#include "common.h"

u_long g_MagicTexture[] = {
#include "magic_meikyo/g_MagicTexture.inc"
};

s32 g_MagicMirrorModel[] = {
#include "magic_meikyo/g_MagicMirrorModel.inc"
};

s32 g_MagicMirrorGlowModel[] = {
#include "magic_meikyo/g_MagicMirrorGlowModel.inc"
};

s32 g_MagicEntryData[] = {
#include "magic_meikyo/g_MagicEntryData.inc"
};
