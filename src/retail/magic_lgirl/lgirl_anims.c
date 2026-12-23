//! PSYQ=3.3 CC1=2.6.3
// Data of the effect lgirl between its pictures and models.
#include "../magic/effect_data.h"

#define PAGE TPAGE(1, 1, 768, 0)
#define PALETTE(row) getClut(768, 255 + (row))

SPRITE_ANIM_OF(1, 13) g_LgirlGlowAnim = {
    SPRITE_ANIM_MARK, 1, {
        {0, 13, {
            SPRITE_QUAD(SPRITE_TRANS, -64, -128, 64, 0, PAGE, PALETTE(0), 64, 64, 64, 64),
            SPRITE_QUAD(SPRITE_TRANS, 0, -128, 128, 0, PAGE, PALETTE(0), 64, 64, 64, 64),
            SPRITE_QUAD(SPRITE_TRANS, 64, -128, 192, 0, PAGE, PALETTE(0), 64, 63, 64, 64),
            SPRITE_QUAD(SPRITE_TRANS, -64, -64, 64, 64, PAGE, PALETTE(0), 64, 64, 64, 64),
            SPRITE_QUAD(SPRITE_TRANS, 0, -64, 128, 64, PAGE, PALETTE(0), 64, 64, 64, 64),
            SPRITE_QUAD(SPRITE_TRANS, 64, -64, 192, 64, PAGE, PALETTE(0), 64, 63, 64, 64),
            SPRITE_QUAD(SPRITE_TRANS, -128, 0, 0, 128, PAGE, PALETTE(0), 64, 64, 64, 64),
            SPRITE_QUAD(SPRITE_TRANS, -64, 0, 64, 128, PAGE, PALETTE(0), 64, 64, 64, 64),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 128, 128, PAGE, PALETTE(0), 64, 64, 64, 64),
            SPRITE_QUAD(SPRITE_TRANS, 64, 0, 192, 128, PAGE, PALETTE(0), 64, 63, 64, 64),
            SPRITE_QUAD(SPRITE_TRANS, -128, 64, 0, 192, PAGE, PALETTE(0), 64, 64, 63, 62),
            SPRITE_QUAD(SPRITE_TRANS, -64, 64, 64, 192, PAGE, PALETTE(0), 64, 64, 63, 62),
            SPRITE_QUAD(SPRITE_TRANS, 0, 64, 128, 192, PAGE, PALETTE(0), 64, 64, 63, 62),
        }},
    },
};
