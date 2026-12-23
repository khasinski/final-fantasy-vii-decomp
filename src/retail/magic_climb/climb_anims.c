//! PSYQ=3.3 CC1=2.6.3
// Animations of the effect climb.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 768, 0)
#define PALETTE(row) getClut(128, 480 + (row))

// g_MagicFlashFrames of the code
SPRITE_ANIM_OF(6, 4) g_ClimbFlashAnim = {
    SPRITE_ANIM_MARK, 6, {
        {0, 4, {
            SPRITE_QUAD(0, -32, -32, 0, 0, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(0, 0, -32, 32, 0, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(0, -32, 0, 0, 32, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(0, 0, 0, 32, 32, PAGE, PALETTE(0), 32, 32, 32, 32),
        }},
        {0, 4, {
            SPRITE_QUAD(0, -32, -32, 64, 0, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(0, 0, -32, 96, 0, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(0, -32, 0, 64, 32, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(0, 0, 0, 96, 32, PAGE, PALETTE(0), 32, 32, 32, 32),
        }},
        {0, 4, {
            SPRITE_QUAD(0, -32, -32, 0, 64, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(0, 0, -32, 32, 64, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(0, -32, 0, 0, 96, PAGE, PALETTE(0), 32, 32, 32, 31),
            SPRITE_QUAD(0, 0, 0, 32, 96, PAGE, PALETTE(0), 32, 32, 32, 31),
        }},
        {0, 4, {
            SPRITE_QUAD(0, -32, -32, 64, 64, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(0, 0, 0, 96, 96, PAGE, PALETTE(0), 32, 32, 32, 31),
            SPRITE_QUAD(0, -32, 0, 64, 96, PAGE, PALETTE(0), 32, 32, 32, 31),
            SPRITE_QUAD(0, 0, -32, 96, 64, PAGE, PALETTE(0), 32, 32, 32, 32),
        }},
        {0, 4, {
            SPRITE_QUAD(0, -32, -32, 128, 0, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(0, 0, -32, 160, 0, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(0, -32, 0, 128, 32, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(0, 0, 0, 160, 32, PAGE, PALETTE(0), 32, 32, 32, 32),
        }},
        {0, 4, {
            SPRITE_QUAD(0, -32, -32, 192, 0, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(0, 0, -32, 224, 0, PAGE, PALETTE(0), 32, 31, 32, 32),
            SPRITE_QUAD(0, -32, 0, 192, 32, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(0, 0, 0, 224, 32, PAGE, PALETTE(0), 32, 31, 32, 32),
        }},
    },
};
