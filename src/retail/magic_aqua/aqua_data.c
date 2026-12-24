//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect aqua, after its pictures and models.
#include "../magic/effect_data.h"

static SPRITE_ANIM_OF(1, 16) s_DropAnim = {
#include "../magic/anim_picture_256.h"
};

SpriteRenderDesc g_MagicDrop = {(SpriteAnim*)&s_DropAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
