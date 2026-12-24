//! PSYQ=3.3 CC1=2.6.3
// The pictures, models and animations of the effect beat, extracted from the disc.
#include <libgte.h>
#include "common.h"

u_long g_MagicTexture[] = {
#include "magic_beat/g_MagicTexture.inc"
};

s32 g_BeatPillarModel[] = {
#include "magic_beat/g_BeatPillarModel.inc"
};

s32 g_MagicEntryData[] = {
#include "magic_beat/g_MagicEntryData.inc"
};
