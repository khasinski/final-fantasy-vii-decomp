//! PSYQ=3.3 CC1=2.6.3
// Animations, descriptors and settings of the effect scope.
#if defined(RETAIL_JP) == defined(JP_PLACE) // the first release has scope_data_jp.c
#include "../magic/effect_data.h"
// The two animations of the flash at the end of a beam. The code finds them behind the model of the inner beam.
static SPRITE_ANIM(8) s_FlashStartAnim = {
#include "../magic/anim_sprite_8_2.h"
};

static SPRITE_ANIM(12) s_FlashEndAnim = {
#include "../magic/anim_sprite_12.h"
};

SpriteRenderDesc g_MagicFlash = {0, {128, 128, 128, SPRITE_POLY}};
s16 g_MagicBeamLevel = 0;
ModelRenderDesc g_MagicBeam = {0, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
#endif
