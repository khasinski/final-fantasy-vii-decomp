//! PSYQ=3.3 CC1=2.6.3
// The animations of the effect matra, between its pictures and models.
#include "../magic/effect_data.h"
#include "../magic/puff_anim.h"

#define TEXTURE_PAGE TPAGE(0, 1, 768, 0)

PuffAnim g_MatraBlastAnim = PUFF_ANIM(SPRITE_TRANS, TEXTURE_PAGE, PALETTE(0));
