//! PSYQ=3.3 CC1=2.6.3
// The pictures, models and animations of the effect lasboss, extracted from the disc.
#include <libgte.h>
#include "common.h"

u_long g_MagicTexture[] = {
#include "magic_lasboss/g_MagicTexture.inc"
};

s32 g_LasbossBeamModel[] = {
#include "magic_lasboss/g_LasbossBeamModel.inc"
};

s32 g_LasbossTunnelModel[] = {
#include "magic_lasboss/g_LasbossTunnelModel.inc"
};

s32 g_LasbossChargeModel[] = {
#include "magic_lasboss/g_LasbossChargeModel.inc"
};

s32 g_LasbossStarburstModel[] = {
#include "magic_lasboss/g_LasbossStarburstModel.inc"
};
