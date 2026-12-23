//! PSYQ=3.3 CC1=2.6.3
// The pictures, models and animations of the effect spark, extracted from the disc.
#include <libgte.h>
#include "common.h"

u_long g_MagicTexture[] = {
#include "magic_spark/g_MagicTexture.inc"
};

s32 g_MagicGlowModel[] = {
#include "magic_spark/g_MagicGlowModel.inc"
};

s32 g_MagicFlashModel[] = {
#include "magic_spark/g_MagicFlashModel.inc"
};
