//! PSYQ=3.3 CC1=2.6.3
// Animations of the effect chi.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 768, 0)
#define PALETTE(row) getClut(128, 480 + (row))

// g_MagicBattleImpactFrameCount is its number of frames.
SPRITE_ANIM(8) g_ChiBattleImpactAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_ROW_64(SPRITE_TRANS, 0, PAGE, PALETTE(0)),
        SPRITE_ROW_64(SPRITE_TRANS, 1, PAGE, PALETTE(0)),
    },
};
