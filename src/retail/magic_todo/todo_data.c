//! PSYQ=3.3 CC1=2.6.3
// Animations and descriptors of the effect todo.
#include "../magic/effect_data.h"
#include "../magic/puff_anim.h"

static PuffAnim s_PuffAnim = PUFF_ANIM(SPRITE_TRANS, TPAGE(0, 1, 768, 0), getClut(128, 480));

SpriteRenderDesc g_MagicPuff = {(SpriteAnim*)&s_PuffAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
