//! PSYQ=3.3 CC1=2.6.3
// Animations of the effect toybox.
#include "../magic/effect_data.h"
#include "../magic/puff_anim.h"

PuffAnim g_ToyboxDustAnim = PUFF_ANIM(SPRITE_TRANS, TPAGE(0, 1, 768, 0), getClut(128, 480));
