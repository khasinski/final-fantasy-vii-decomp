//! PSYQ=3.3 CC1=2.6.3
// The pictures, models and animations of the effect gaisei, extracted from the disc.
#include <libgte.h>
#include "common.h"

u_long g_MagicTexture[] = {
#include "magic_gaisei/g_MagicTexture.inc"
};

s32 g_GaiseiGlowModel[] = {
#include "magic_gaisei/g_GaiseiGlowModel.inc"
};

s32 g_GaiseiBlastModel[] = {
#include "magic_gaisei/g_GaiseiBlastModel.inc"
};

s32 g_MagicGroundFromModel[] = {
#include "magic_gaisei/g_MagicGroundFromModel.inc"
};

s32 g_MagicGroundToModel[] = {
#include "magic_gaisei/g_MagicGroundToModel.inc"
};

s32 g_MagicGroundModel[] = {
#include "magic_gaisei/g_MagicGroundModel.inc"
};

s32 g_MagicEntryData[] = {
#include "magic_gaisei/g_MagicEntryData.inc"
};
