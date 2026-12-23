//! PSYQ=3.3 CC1=2.6.3
// The pictures, models and animations of the effect shinra, extracted from the disc.
#include <libgte.h>
#include "common.h"

u_long g_MagicTexture[] = {
#include "magic_shinra/g_MagicTexture.inc"
};

s32 g_ShinraRingModel[] = {
#include "magic_shinra/g_ShinraRingModel.inc"
};

s32 g_ShinraBeamModel[] = {
#include "magic_shinra/g_ShinraBeamModel.inc"
};

SVECTOR g_MagicBeamThin[] = {
#include "magic_shinra/g_MagicBeamThin.inc"
};

SVECTOR g_MagicBeamWide[] = {
#include "magic_shinra/g_MagicBeamWide.inc"
};

s32 g_MagicEntryData[] = {
#include "magic_shinra/g_MagicEntryData.inc"
};
