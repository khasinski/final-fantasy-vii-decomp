//! PSYQ=3.3 CC1=2.6.3
// Animations of the effect thundg2.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 896, 0)
#define PALETTE(row) getClut(128, 480 + (row))

// The bolt itself. The code finds it behind the picture, at an offset from g_MagicTexture.
static SPRITE_ANIM_OF(1, 2) s_BoltAnim = {
    SPRITE_ANIM_MARK, 1, {
        {0, 2, {
            SPRITE_QUAD(SPRITE_TRANS, 12, -248, 64, 0, PAGE, PALETTE(0), 64, 63, 96, 96),
            SPRITE_QUAD(SPRITE_TRANS, -68, -152, 0, 96, PAGE, PALETTE(0), 128, 127, 160, 159),
        }},
    },
};
