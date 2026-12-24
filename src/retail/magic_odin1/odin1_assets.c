//! PSYQ=3.3 CC1=2.6.3
// The pictures, models and animations of the effect odin1, extracted from the disc.
#include <libgte.h>
#include "common.h"

u_long g_MagicTim[0x8100] = {
#include "magic_odin1/g_MagicTim.inc"
};

s32 g_MagicShellModel[] = {
#include "magic_odin1/g_MagicShellModel.inc"
};

s32 g_MagicCoreModel[] = {
#include "magic_odin1/g_MagicCoreModel.inc"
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

SVECTOR g_MagicShellShape[] = {
#include "magic_odin1/g_MagicShellShape.inc"
};

SVECTOR g_MagicCoreShape[] = {
#include "magic_odin1/g_MagicCoreShape.inc"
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
