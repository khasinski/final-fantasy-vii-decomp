//! PSYQ=3.3 CC1=2.6.3
// The pictures, models and animations of the effect break, extracted from the disc.
#include <libgte.h>
#include "common.h"

u_long g_MagicTexture[] = {
#include "magic_break/g_MagicTexture.inc"
};

s32 g_BreakWhirlModel[] = {
#include "magic_break/g_BreakWhirlModel.inc"
};

s32 g_BreakPillarModel[] = {
#include "magic_break/g_BreakPillarModel.inc"
};

s32 g_BreakRingModel[] = {
#include "magic_break/g_BreakRingModel.inc"
};
