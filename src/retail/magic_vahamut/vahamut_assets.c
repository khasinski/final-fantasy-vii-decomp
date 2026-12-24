//! PSYQ=3.3 CC1=2.6.3
// The pictures, models and animations of the effect vahamut, extracted from the disc.
#include <libgte.h>
#include "common.h"

u_long g_MagicTexture[0x8100] = {
#include "magic_vahamut/g_MagicTexture.inc"
};

s32 g_VahamutSkyModel[] = {
#include "magic_vahamut/g_VahamutSkyModel.inc"
};

SVECTOR g_MagicShapeTarget[] = {
#include "magic_vahamut/g_MagicShapeTarget.inc"
};

s32 g_VahamutPillarModel[] = {
#include "magic_vahamut/g_VahamutPillarModel.inc"
};

s32 g_VahamutStormModel[] = {
#include "magic_vahamut/g_VahamutStormModel.inc"
};

s32 g_VahamutChargeModel[] = {
#include "magic_vahamut/g_VahamutChargeModel.inc"
};

s32 g_VahamutBeamHeadModel[] = {
#include "magic_vahamut/g_VahamutBeamHeadModel.inc"
};

s32 g_VahamutBeamModel[] = {
#include "magic_vahamut/g_VahamutBeamModel.inc"
};

s32 g_VahamutHaloModel[] = {
#include "magic_vahamut/g_VahamutHaloModel.inc"
};

s32 g_VahamutBurstSphereModel[] = {
#include "magic_vahamut/g_VahamutBurstSphereModel.inc"
};

s32 g_VahamutRingModel[] = {
#include "magic_vahamut/g_VahamutRingModel.inc"
};

s32 g_VahamutGlowModel[] = {
#include "magic_vahamut/g_VahamutGlowModel.inc"
};

s32 g_MagicEntryData[] = {
#include "magic_vahamut/g_MagicEntryData.inc"
};
