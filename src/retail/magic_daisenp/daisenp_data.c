//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect daisenp, after its pictures and models.
#include "../magic/effect_data.h"
#include "../magic/puff_anim.h"

#define PAGE TPAGE(0, 2, 768, 0)
#define PALETTE(row) getClut(128, 480 + (row))

static PuffAnim s_PuffAnim = PUFF_ANIM(SPRITE_TRANS, PAGE, PALETTE(0));

SpriteRenderDesc g_MagicPuff = {(SpriteAnim*)&s_PuffAnim, {36, 36, 36, SPRITE_POLY_TRANS}};
SpriteRenderDesc g_MagicDustSprite = {(SpriteAnim*)&s_PuffAnim, {64, 64, 64, SPRITE_POLY_TRANS}};
