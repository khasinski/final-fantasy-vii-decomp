//! PSYQ=3.3 CC1=2.6.3
// The pictures, models and animations of the effect knights, extracted from the disc.
#include <libgte.h>
#include "common.h"

s32 g_KnightsSpinSphereModel[] = {
#include "magic_knights/g_KnightsSpinSphereModel.inc"
};

s32 g_KnightsCastBurstModel[] = {
#include "magic_knights/g_KnightsCastBurstModel.inc"
};

s32 g_KnightsRockModel[] = {
#include "magic_knights/g_KnightsRockModel.inc"
};

u_long g_MagicKnightFileA[0x8200] = {
#include "magic_knights/g_MagicKnightFileA.inc"
};
