//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect aqua, after its pictures and models.
#include "../magic/effect_data.h"

#define PAGE TPAGE(1, 1, 768, 0)
#define PALETTE(row) getClut(768, 255 + (row))

static SPRITE_ANIM_OF(1, 16) s_SplashAnim = {
    SPRITE_ANIM_MARK, 1, {
        {0, 16, {
            SPRITE_QUAD(SPRITE_TRANS, -128, -128, 0, 0, PAGE, PALETTE(0), 64, 64, 64, 64),
            SPRITE_QUAD(SPRITE_TRANS, -64, -128, 64, 0, PAGE, PALETTE(0), 64, 64, 64, 64),
            SPRITE_QUAD(SPRITE_TRANS, 0, -128, 128, 0, PAGE, PALETTE(0), 64, 64, 64, 64),
            SPRITE_QUAD(SPRITE_TRANS, 64, -128, 192, 0, PAGE, PALETTE(0), 64, 63, 64, 64),
            SPRITE_QUAD(SPRITE_TRANS, -128, -64, 0, 64, PAGE, PALETTE(0), 64, 64, 64, 64),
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
            SPRITE_QUAD(SPRITE_TRANS, 64, 64, 192, 192, PAGE, PALETTE(0), 64, 63, 63, 62),
        }},
    },
};

SpriteRenderDesc g_MagicSplash = {(SpriteAnim*)&s_SplashAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
