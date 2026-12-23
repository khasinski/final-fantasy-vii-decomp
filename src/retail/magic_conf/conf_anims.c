//! PSYQ=3.3 CC1=2.6.3
// Animations of the effect conf.
#include "../magic/effect_data.h"
#include "../magic/puff_anim.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)
#define PALETTE(row) getClut(128, 481 + (row))

SPRITE_ANIM_OF(1, 4) g_ConfStarAnim = {
    SPRITE_ANIM_MARK, 1, {
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -64, -64, 0, 0, PAGE(1, 896, 0), PALETTE(1), 64, 64, 64, 64),
            SPRITE_QUAD(SPRITE_TRANS, 0, -64, 64, 0, PAGE(1, 896, 0), PALETTE(1), 64, 63, 64, 64),
            SPRITE_QUAD(SPRITE_TRANS, -64, 0, 0, 64, PAGE(1, 896, 0), PALETTE(1), 64, 64, 64, 63),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 64, 64, PAGE(1, 896, 0), PALETTE(1), 64, 63, 64, 63),
        }},
    },
};

PuffAnimFull g_ConfDustAnim = PUFF_ANIM_FULL(SPRITE_TRANS, PAGE(1, 832, 0), PALETTE(0));
