//! PSYQ=3.3 CC1=2.6.3
// The pictures, models and animations of the effect titan, extracted from the disc.
#include <libgte.h>
#include "common.h"

u_long g_MagicTextures[] = {
#include "magic_titan/g_MagicTextures.inc"
};

s32 g_MagicGroundModel[] = {
#include "magic_titan/g_MagicGroundModel.inc"
};

SVECTOR g_MagicStoneVertices[] = {
#include "magic_titan/g_MagicStoneVertices.inc"
};

s32 g_TitanPitModel[] = {
#include "magic_titan/g_TitanPitModel.inc"
};

s32 g_MagicPlateModel[] = {
#include "magic_titan/g_MagicPlateModel.inc"
};

s32 g_MagicHoleModel[] = {
#include "magic_titan/g_MagicHoleModel.inc"
};
