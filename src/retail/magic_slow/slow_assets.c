//! PSYQ=3.3 CC1=2.6.3
// The pictures, models and animations of the effect slow, extracted from the disc.
#include <libgte.h>
#include "common.h"

u_long g_MagicTexture[] = {
#include "magic_slow/g_MagicTexture.inc"
};

s32 g_MagicClock[] = {
#include "magic_slow/g_MagicClock.inc"
};

s32 g_MagicClosedClock[] = {
#include "magic_slow/g_MagicClosedClock.inc"
};

SVECTOR g_SlowUnusedClosedShape[] = {
#include "magic_slow/g_SlowUnusedClosedShape.inc"
};

SVECTOR g_MagicOpenShape[] = {
#include "magic_slow/g_MagicOpenShape.inc"
};

SVECTOR g_MagicFlatShape[] = {
#include "magic_slow/g_MagicFlatShape.inc"
};

s32 g_SlowHandModel[] = {
#include "magic_slow/g_SlowHandModel.inc"
};
