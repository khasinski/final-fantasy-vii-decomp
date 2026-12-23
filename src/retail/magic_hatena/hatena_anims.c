//! PSYQ=3.3 CC1=2.6.3
// Data of the effect hatena between its pictures and models.
#include "../magic/effect_data.h"
#include "../magic/puff_anim.h"

#define PAGE TPAGE(0, 1, 768, 0)
#define PALETTE(row) getClut(128, 480 + (row))

PuffAnim g_HatenaDustAnim = PUFF_ANIM(SPRITE_TRANS, PAGE, PALETTE(0));
