//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect meikyo, after its pictures and models.
#include "../magic/effect_data.h"

extern SpriteAnim g_MeikyoGlintAnim;

SpriteRenderDesc g_MagicGlint = {&g_MeikyoGlintAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
ModelRenderDesc g_MagicMirror = {0, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
