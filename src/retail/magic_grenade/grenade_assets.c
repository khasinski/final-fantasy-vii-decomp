//! PSYQ=3.3 CC1=2.6.3
// The pictures, models and animations of the effect grenade, extracted from the disc.
#include <libgte.h>
#include "common.h"

s32 g_MagicEntryData[] = {
#include "magic_grenade/g_MagicEntryData.inc"
};

u_long g_MagicTexture[] = {
#include "magic_grenade/g_MagicTexture.inc"
};

s32 g_GrenadeFireModel[] = {
#include "magic_grenade/g_GrenadeFireModel.inc"
};

s32 g_GrenadeFireShadeModel[] = {
#include "magic_grenade/g_GrenadeFireShadeModel.inc"
};

s32 g_GrenadeBlastWaveModel[] = {
#include "magic_grenade/g_GrenadeBlastWaveModel.inc"
};

s32 g_GrenadeShockwaveModel[] = {
#include "magic_grenade/g_GrenadeShockwaveModel.inc"
};

s32 g_GrenadeGroundGlowModel[] = {
#include "magic_grenade/g_GrenadeGroundGlowModel.inc"
};
