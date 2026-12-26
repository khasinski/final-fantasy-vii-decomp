//! PSYQ=3.3 CC1=2.6.3
// The pictures, models and animations of the effect vahamut0, extracted from the disc.
#include <libgte.h>
#include "common.h"

u_long g_MagicFile[0x8200] = {
#include "magic_vahamut0/g_MagicFile.inc"
};

s32 g_MagicEntryData[] = {
#include "magic_vahamut0/g_MagicEntryData.inc"
};
