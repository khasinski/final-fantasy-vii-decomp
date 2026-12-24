//! PSYQ=3.3 CC1=2.6.3
// The pictures, models and animations of the effect gaishu, extracted from the disc.
#include <libgte.h>
#include "common.h"

u_long g_MagicTexture[] = {
#include "magic_gaishu/g_MagicTexture.inc"
};

s32 g_GaishuCylinderModel[] = {
#include "magic_gaishu/g_GaishuCylinderModel.inc"
};

s32 g_GaishuRingModel[] = {
#include "magic_gaishu/g_GaishuRingModel.inc"
};

s32 g_MagicEntryData[] = {
#include "magic_gaishu/g_MagicEntryData.inc"
};
