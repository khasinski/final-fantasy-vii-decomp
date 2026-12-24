//! PSYQ=3.3 CC1=2.6.3
// The pictures, models and animations of the effect geki2, extracted from the disc.
#include <libgte.h>
#include "common.h"

#ifdef RETAIL_JP
u_long g_MagicTexture[] = {
#include "magic_geki2/g_MagicTexture.inc"
};

s32 g_Geki2RingModel[] = {
#include "magic_geki2/g_Geki2RingModel.inc"
};

s32 g_Geki2DomeModel1[] = {
#include "magic_geki2/g_Geki2DomeModel1.inc"
};

s32 g_Geki2DomeModel2[] = {
#include "magic_geki2/g_Geki2DomeModel2.inc"
};

s32 g_Geki2DomeModel3[] = {
#include "magic_geki2/g_Geki2DomeModel3.inc"
};

s32 g_Geki2DomeModel4[] = {
#include "magic_geki2/g_Geki2DomeModel4.inc"
};

s32 g_Geki2CrackModel1[] = {
#include "magic_geki2/g_Geki2CrackModel1.inc"
};

s32 g_Geki2CrackModel2[] = {
#include "magic_geki2/g_Geki2CrackModel2.inc"
};

s32 g_Geki2CrackModel3[] = {
#include "magic_geki2/g_Geki2CrackModel3.inc"
};

s32 g_Geki2CrackModel4[] = {
#include "magic_geki2/g_Geki2CrackModel4.inc"
};

s32 g_Geki2SwirlModel1[] = {
#include "magic_geki2/g_Geki2SwirlModel1.inc"
};

s32 g_Geki2SwirlModel2[] = {
#include "magic_geki2/g_Geki2SwirlModel2.inc"
};

s32 g_Geki2SwirlModel3[] = {
#include "magic_geki2/g_Geki2SwirlModel3.inc"
};

s32 g_Geki2SwirlModel4[] = {
#include "magic_geki2/g_Geki2SwirlModel4.inc"
};

s32 g_Geki2ShockwaveModel[] = {
#include "magic_geki2/g_Geki2ShockwaveModel.inc"
};

s32 g_Geki2FocusModel[] = {
#include "magic_geki2/g_Geki2FocusModel.inc"
};
#else
u_long g_MagicTexture[] = {
#include "magic_geki2/g_MagicTexture.inc"
};

s32 g_Geki2UnusedCylinderModel[] = {
#include "magic_geki2/g_Geki2UnusedCylinderModel.inc"
};

s32 g_Geki2DomeModel1[] = {
#include "magic_geki2/g_Geki2DomeModel1.inc"
};

s32 g_Geki2DomeModel2[] = {
#include "magic_geki2/g_Geki2DomeModel2.inc"
};

s32 g_Geki2DomeModel3[] = {
#include "magic_geki2/g_Geki2DomeModel3.inc"
};

s32 g_Geki2DomeModel4[] = {
#include "magic_geki2/g_Geki2DomeModel4.inc"
};

s32 g_Geki2CrackModel1[] = {
#include "magic_geki2/g_Geki2CrackModel1.inc"
};

s32 g_Geki2CrackModel2[] = {
#include "magic_geki2/g_Geki2CrackModel2.inc"
};

s32 g_Geki2CrackModel3[] = {
#include "magic_geki2/g_Geki2CrackModel3.inc"
};

s32 g_Geki2CrackModel4[] = {
#include "magic_geki2/g_Geki2CrackModel4.inc"
};

s32 g_Geki2ColumnModel[] = {
#include "magic_geki2/g_Geki2ColumnModel.inc"
};

s32 g_Geki2RingModel[] = {
#include "magic_geki2/g_Geki2RingModel.inc"
};
#endif
