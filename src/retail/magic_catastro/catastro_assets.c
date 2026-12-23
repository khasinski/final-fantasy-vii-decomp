//! PSYQ=3.3 CC1=2.6.3
// The pictures, models and animations of the effect catastro, extracted from the disc.
#include <libgte.h>
#include "common.h"

u_long g_MagicTexture[] = {
#include "magic_catastro/g_MagicTexture.inc"
};

s32 g_CatastroBeamModel[] = {
#include "magic_catastro/g_CatastroBeamModel.inc"
};

s32 g_CatastroFlareModel[] = {
#include "magic_catastro/g_CatastroFlareModel.inc"
};

s32 g_CatastroGlowModel[] = {
#include "magic_catastro/g_CatastroGlowModel.inc"
};

s32 g_MagicEntryData[] = {
#include "magic_catastro/g_MagicEntryData.inc"
};
