//! PSYQ=3.3 CC1=2.6.3
// Animations of the effect faiga.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 896, 0)
#define PALETTE(row) getClut(128, 482 + (row))

SPRITE_ANIM_OF(1, 4) g_FaigaBallAnim = {
    SPRITE_ANIM_MARK, 1, {
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -64, -64, 0, 0, PAGE, PALETTE(0), 64, 64, 64, 64),
            SPRITE_QUAD(SPRITE_TRANS, 0, -64, 64, 0, PAGE, PALETTE(0), 64, 64, 64, 64),
            SPRITE_QUAD(SPRITE_TRANS, -64, 0, 0, 64, PAGE, PALETTE(0), 64, 64, 64, 63),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 64, 64, PAGE, PALETTE(0), 64, 64, 64, 63),
        }},
    },
};

SPRITE_ANIM_OF(8, 4) g_FaigaFlameAnim = {
    SPRITE_ANIM_MARK, 8, {
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 0, 128, PAGE, PALETTE(1), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 32, 128, PAGE, PALETTE(1), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 0, 160, PAGE, PALETTE(1), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 32, 160, PAGE, PALETTE(1), 32, 32, 32, 32),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 64, 128, PAGE, PALETTE(1), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 96, 128, PAGE, PALETTE(1), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 64, 160, PAGE, PALETTE(1), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 96, 160, PAGE, PALETTE(1), 32, 32, 32, 32),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 128, 128, PAGE, PALETTE(1), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 160, 128, PAGE, PALETTE(1), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 128, 160, PAGE, PALETTE(1), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 160, 160, PAGE, PALETTE(1), 32, 32, 32, 32),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 192, 128, PAGE, PALETTE(1), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 224, 128, PAGE, PALETTE(1), 32, 31, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 192, 160, PAGE, PALETTE(1), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 224, 160, PAGE, PALETTE(1), 32, 31, 32, 32),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 0, 192, PAGE, PALETTE(1), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 32, 192, PAGE, PALETTE(1), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 0, 224, PAGE, PALETTE(1), 32, 32, 32, 31),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 32, 224, PAGE, PALETTE(1), 32, 32, 32, 31),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 64, 192, PAGE, PALETTE(1), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 96, 192, PAGE, PALETTE(1), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 64, 224, PAGE, PALETTE(1), 32, 32, 32, 31),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 96, 224, PAGE, PALETTE(1), 32, 32, 32, 31),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 128, 192, PAGE, PALETTE(1), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 160, 192, PAGE, PALETTE(1), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 128, 224, PAGE, PALETTE(1), 32, 32, 32, 31),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 160, 224, PAGE, PALETTE(1), 32, 32, 32, 31),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 192, 192, PAGE, PALETTE(1), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 224, 192, PAGE, PALETTE(1), 32, 31, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 192, 224, PAGE, PALETTE(1), 32, 32, 32, 31),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 224, 224, PAGE, PALETTE(1), 32, 31, 32, 31),
        }},
    },
};
