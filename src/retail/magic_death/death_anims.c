//! PSYQ=3.3 CC1=2.6.3
// Animations of the effect death.
#include "../magic/effect_data.h"
#include "../magic/puff_anim.h"

#define PAGE TPAGE(0, 2, 832, 0)
#define PALETTE(row) getClut(128, 481 + (row))

PuffAnimFull g_DeathSkullOutAnim = PUFF_ANIM_FULL(SPRITE_TRANS, PAGE, PALETTE(0));
