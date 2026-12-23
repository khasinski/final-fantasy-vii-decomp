//! PSYQ=3.3 CC1=2.6.3
// Animations, descriptors and settings of the effect smkball.
#include "../magic/effect_data.h"
#include "../magic/puff_anim.h"

#define PAGE TPAGE(0, 1, 768, 0)
#define PALETTE(row) getClut(128, 480 + (row))

PuffAnim g_MagicPuffFrames = PUFF_ANIM(0, PAGE, PALETTE(0));

MATRIX g_MagicScreenMatrix = {{{0x1000, 0, 0}, {0, 0x1000, 0}, {0, 0, 0x1000}}, {0, 0, 0}};
SpriteRenderDesc g_MagicPuff = {(SpriteAnim*)&g_MagicPuffFrames, {128, 128, 128, SPRITE_POLY_TRANS}};
