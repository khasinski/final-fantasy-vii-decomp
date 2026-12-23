//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect ayasii, after its pictures and models.
#include "../magic/effect_data.h"
#include "../magic/puff_anim.h"

#define PAGE TPAGE(0, 1, 768, 0)
#define PALETTE(row) getClut(128, 480 + (row))

static PuffAnim s_PuffAnim = PUFF_ANIM(SPRITE_TRANS, PAGE, PALETTE(0));

SpriteRenderDesc g_MagicPuff = {(SpriteAnim*)&s_PuffAnim, {32, 32, 32, SPRITE_POLY_TRANS}};
