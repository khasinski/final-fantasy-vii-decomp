//! PSYQ=3.3 CC1=2.6.3
// The pictures, models and animations of the effect hakou, extracted from the disc.
#include <libgte.h>
#include "common.h"

u_long g_MagicTexture[] = {
#include "magic_hakou/g_MagicTexture.inc"
};

s32 g_HakouWaveModel[] = {
#include "magic_hakou/g_HakouWaveModel.inc"
};

s32 g_MagicEntryData[] = {
#include "magic_hakou/g_MagicEntryData.inc"
};
