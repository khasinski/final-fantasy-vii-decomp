//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect lv4jibak, after its pictures and models.
#include "../magic/effect_data.h"
#include "../magic/puff_anim.h"

#define PAGE TPAGE(0, 1, 768, 0)
#define PALETTE(row) getClut(128, 480 + (row))

static PuffAnim s_SparkAnim = PUFF_ANIM(SPRITE_TRANS, PAGE, PALETTE(0));

VECTOR g_MagicForward = {0, 0, -0x1000};
// not used
VECTOR g_MagicUnusedUp = {0, -0x1000, 0};
SpriteRenderDesc g_MagicSpark = {(SpriteAnim*)&s_SparkAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
