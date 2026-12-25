//! PSYQ=3.3 CC1=2.6.3
// The pictures, models and animations of the effect odin1, extracted from the disc.
#include <libgte.h>
#include "common.h"

u_long g_MagicTim[0x8100] = {
#include "magic_odin1/g_MagicTim.inc"
};

s32 g_MagicUpperCloudsModel[] = {
#include "magic_odin1/g_MagicUpperCloudsModel.inc"
};

s32 g_MagicLowerCloudsModel[] = {
#include "magic_odin1/g_MagicLowerCloudsModel.inc"
};

s32 g_Odin1RingModel[] = {
#include "magic_odin1/g_Odin1RingModel.inc"
};

s32 g_Odin1GlareModel[] = {
#include "magic_odin1/g_Odin1GlareModel.inc"
};

s32 g_Odin1ShockwaveModel[] = {
#include "magic_odin1/g_Odin1ShockwaveModel.inc"
};

SVECTOR g_MagicUpperCloudsShape[] = {
#include "magic_odin1/g_MagicUpperCloudsShape.inc"
};

SVECTOR g_MagicLowerCloudsShape[] = {
#include "magic_odin1/g_MagicLowerCloudsShape.inc"
};

s32 g_Odin1PortalModel[] = {
#include "magic_odin1/g_Odin1PortalModel.inc"
};

s32 g_Odin1SpearModel[] = {
#include "magic_odin1/g_Odin1SpearModel.inc"
};

s32 g_Odin1SpearShineModel[] = {
#include "magic_odin1/g_Odin1SpearShineModel.inc"
};

s32 g_MagicEntryData[] = {
#include "magic_odin1/g_MagicEntryData.inc"
};
