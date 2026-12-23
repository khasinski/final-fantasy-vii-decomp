//! PSYQ=3.3 CC1=2.6.3
// The pictures, models and animations of the effect brizag, extracted from the disc.
#include <libgte.h>
#include "common.h"

u_long g_MagicTim[] = {
#include "magic_brizag/g_MagicTim.inc"
};

s32 g_MagicSpikeModel[] = {
#include "magic_brizag/g_MagicSpikeModel.inc"
};

s32 g_MagicIce[] = {
#include "magic_brizag/g_MagicIce.inc"
};
