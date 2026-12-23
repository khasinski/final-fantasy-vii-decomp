//! PSYQ=3.3 CC1=2.6.3
// Animations of the effect raise.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 896, 0)
#define PALETTE(row) getClut(128, 481 + (row))

SPRITE_ANIM_OF(1, 4) g_RaiseFeatherAnim = {
    SPRITE_ANIM_MARK, 1, {
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 128, 0, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 160, 0, PAGE, PALETTE(0), 32, 31, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 128, 32, PAGE, PALETTE(0), 32, 32, 32, 31),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 160, 32, PAGE, PALETTE(0), 32, 31, 32, 31),
        }},
    },
};
