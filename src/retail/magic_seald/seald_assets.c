//! PSYQ=3.3 CC1=2.6.3
// The pictures, models and animations of the effect seald, extracted from the disc.
#include <libgte.h>
#include "common.h"

u_long g_MagicTexture[] = {
#include "magic_seald/g_MagicTexture.inc"
};

s32 g_MagicSealModel[] = {
#include "magic_seald/g_MagicSealModel.inc"
};

s32 g_MagicGlowModel[] = {
#include "magic_seald/g_MagicGlowModel.inc"
};
