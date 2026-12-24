//! PSYQ=3.3 CC1=2.6.3
// The pictures, models and animations of the effect tail, extracted from the disc.
#include <libgte.h>
#include "common.h"

u_long g_MagicTexture[] = {
#include "magic_tail/g_MagicTexture.inc"
};

s32 g_TailFunnelModel[] = {
#include "magic_tail/g_TailFunnelModel.inc"
};

s32 g_TailMuzzleGlowModel[] = {
#include "magic_tail/g_TailMuzzleGlowModel.inc"
};

s32 g_TailBeamModel[] = {
#include "magic_tail/g_TailBeamModel.inc"
};
