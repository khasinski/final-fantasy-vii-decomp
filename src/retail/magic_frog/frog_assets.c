//! PSYQ=3.3 CC1=2.6.3
// The pictures, models and animations of the effect frog, extracted from the disc.
#include <libgte.h>
#include "common.h"

u_long g_MagicTexture[] = {
#include "magic_frog/g_MagicTexture.inc"
};

s32 g_MagicBeamInner[] = {
#include "magic_frog/g_MagicBeamInner.inc"
};

s32 g_MagicBeamOuter[] = {
#include "magic_frog/g_MagicBeamOuter.inc"
};

s32 g_FrogCloudModel[] = {
#include "magic_frog/g_FrogCloudModel.inc"
};
