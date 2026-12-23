//! PSYQ=3.3 CC1=2.6.3
// Data of the effect hades between its pictures and models.
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)
#define PALETTE(row) getClut(128, 483 + (row))

SPRITE_ANIM(8) g_HadesFireAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_FRAME(SPRITE_TRANS, -16, -32, 0, 128, PAGE(1, 768, 0), PALETTE(0), 32, 32, 48, 47),
        SPRITE_FRAME(SPRITE_TRANS, -16, -32, 32, 128, PAGE(1, 768, 0), PALETTE(0), 32, 32, 48, 47),
        SPRITE_FRAME(SPRITE_TRANS, -16, -32, 64, 128, PAGE(1, 768, 0), PALETTE(0), 32, 32, 48, 47),
        SPRITE_FRAME(SPRITE_TRANS, -16, -32, 96, 128, PAGE(1, 768, 0), PALETTE(0), 32, 32, 48, 47),
        SPRITE_FRAME(SPRITE_TRANS, -16, -32, 128, 128, PAGE(1, 768, 0), PALETTE(0), 32, 32, 48, 47),
        SPRITE_FRAME(SPRITE_TRANS, -16, -32, 160, 128, PAGE(1, 768, 0), PALETTE(0), 32, 32, 48, 47),
        SPRITE_FRAME(SPRITE_TRANS, -16, -32, 192, 128, PAGE(1, 768, 0), PALETTE(0), 32, 32, 48, 47),
        SPRITE_FRAME(SPRITE_TRANS, -16, -32, 224, 128, PAGE(1, 768, 0), PALETTE(0), 32, 31, 48, 47),
    },
};

// not used
static SPRITE_ANIM(1) s_UnusedAnim = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 64, 64, PAGE(1, 768, 0), PALETTE(1), 64, 63, 64, 63),
    },
};

SPRITE_ANIM(16) g_MagicFlowFrames = {
    SPRITE_ANIM_MARK, 16, {
        SPRITE_ROW_64(SPRITE_TRANS, 0, PAGE(1, 832, 0), PALETTE(2)),
        SPRITE_ROW_64(SPRITE_TRANS, 1, PAGE(1, 832, 0), PALETTE(2)),
        SPRITE_ROW_64(SPRITE_TRANS, 2, PAGE(1, 832, 0), PALETTE(2)),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 0, 192, PAGE(1, 832, 0), PALETTE(2), 64, 64, 63, 62),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 64, 192, PAGE(1, 832, 0), PALETTE(2), 64, 64, 63, 62),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 128, 192, PAGE(1, 832, 0), PALETTE(2), 64, 64, 63, 62),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 192, 192, PAGE(1, 832, 0), PALETTE(2), 64, 63, 63, 62),
    },
};
