//! PSYQ=3.3 CC1=2.6.3
// Animations of the effect graviga2.
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)
#define PALETTE(row) getClut(128, 482 + (row))

// g_MagicHaloFrames is its number of frames.
SPRITE_ANIM(12) g_Graviga2HaloAnim = {
    SPRITE_ANIM_MARK, 12, {
        SPRITE_CELL(128, SPRITE_TRANS, 0, 0, PAGE(1, 768, 0), PALETTE(0)),
        SPRITE_CELL(128, SPRITE_TRANS, 1, 0, PAGE(1, 768, 0), PALETTE(0)),
        SPRITE_CELL(128, SPRITE_TRANS, 0, 1, PAGE(1, 768, 0), PALETTE(0)),
        SPRITE_CELL(128, SPRITE_TRANS, 1, 1, PAGE(1, 768, 0), PALETTE(0)),
        SPRITE_CELL(128, SPRITE_TRANS, 0, 0, PAGE(1, 832, 0), PALETTE(0)),
        SPRITE_CELL(128, SPRITE_TRANS, 1, 0, PAGE(1, 832, 0), PALETTE(0)),
        SPRITE_CELL(128, SPRITE_TRANS, 0, 1, PAGE(1, 832, 0), PALETTE(0)),
        SPRITE_CELL(128, SPRITE_TRANS, 1, 1, PAGE(1, 832, 0), PALETTE(0)),
        SPRITE_CELL(128, SPRITE_TRANS, 0, 0, PAGE(1, 896, 0), PALETTE(0)),
        SPRITE_CELL(128, SPRITE_TRANS, 1, 0, PAGE(1, 896, 0), PALETTE(0)),
        SPRITE_CELL(128, SPRITE_TRANS, 0, 1, PAGE(1, 896, 0), PALETTE(0)),
        SPRITE_CELL(128, SPRITE_TRANS, 1, 1, PAGE(1, 896, 0), PALETTE(0)),
    },
};
