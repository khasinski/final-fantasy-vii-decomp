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

s32 g_GrenadeScorchModel[] = {
#include "magic_grenade/g_GrenadeScorchModel.inc"
};

s32 g_GrenadeFlashModel[] = {
#include "magic_grenade/g_GrenadeFlashModel.inc"
};

s32 g_GrenadeCoreModel[] = {
#include "magic_grenade/g_GrenadeCoreModel.inc"
};
