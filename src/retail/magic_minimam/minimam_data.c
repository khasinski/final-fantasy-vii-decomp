//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect minimam, after its pictures and models.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 768, 0)
#define PALETTE(row) getClut(128, 480 + (row))

static SPRITE_ANIM_OF(8, 4) s_PuffAnim = {
    SPRITE_ANIM_MARK, 8, {
        {0, 4, {
            SPRITE_PLAIN_QUAD(SPRITE_TRANS, -32, 0, 0, 0, PAGE, PALETTE(0), 32, 32),
            SPRITE_PLAIN_QUAD(SPRITE_TRANS, 0, 0, 32, 0, PAGE, PALETTE(0), 32, 32),
            SPRITE_PLAIN_QUAD(SPRITE_TRANS, -32, 32, 0, 32, PAGE, PALETTE(0), 32, 32),
            SPRITE_PLAIN_QUAD(SPRITE_TRANS, 0, 32, 32, 32, PAGE, PALETTE(0), 32, 32),
        }},
        {0, 4, {
            SPRITE_PLAIN_QUAD(SPRITE_TRANS, -32, 0, 64, 0, PAGE, PALETTE(0), 32, 32),
            SPRITE_PLAIN_QUAD(SPRITE_TRANS, 0, 0, 96, 0, PAGE, PALETTE(0), 32, 32),
            SPRITE_PLAIN_QUAD(SPRITE_TRANS, -32, 32, 64, 32, PAGE, PALETTE(0), 32, 32),
            SPRITE_PLAIN_QUAD(SPRITE_TRANS, 0, 32, 96, 32, PAGE, PALETTE(0), 32, 32),
        }},
        {0, 4, {
            SPRITE_PLAIN_QUAD(SPRITE_TRANS, -32, 0, 128, 0, PAGE, PALETTE(0), 32, 32),
            SPRITE_PLAIN_QUAD(SPRITE_TRANS, 0, 0, 160, 0, PAGE, PALETTE(0), 32, 32),
            SPRITE_PLAIN_QUAD(SPRITE_TRANS, -32, 32, 128, 32, PAGE, PALETTE(0), 32, 32),
            SPRITE_PLAIN_QUAD(SPRITE_TRANS, 0, 32, 160, 32, PAGE, PALETTE(0), 32, 32),
        }},
        {0, 4, {
            SPRITE_PLAIN_QUAD(SPRITE_TRANS, -32, 0, 192, 0, PAGE, PALETTE(0), 32, 32),
            SPRITE_PLAIN_QUAD(SPRITE_TRANS, 0, 0, 224, 0, PAGE, PALETTE(0), 31, 32),
            SPRITE_PLAIN_QUAD(SPRITE_TRANS, -32, 32, 192, 32, PAGE, PALETTE(0), 32, 32),
            SPRITE_PLAIN_QUAD(SPRITE_TRANS, 0, 32, 224, 32, PAGE, PALETTE(0), 31, 32),
        }},
        {0, 4, {
            SPRITE_PLAIN_QUAD(SPRITE_TRANS, -32, 0, 0, 64, PAGE, PALETTE(0), 32, 32),
            SPRITE_PLAIN_QUAD(SPRITE_TRANS, 0, 0, 32, 64, PAGE, PALETTE(0), 32, 32),
            SPRITE_PLAIN_QUAD(SPRITE_TRANS, -32, 32, 0, 96, PAGE, PALETTE(0), 32, 31),
            SPRITE_PLAIN_QUAD(SPRITE_TRANS, 0, 32, 32, 96, PAGE, PALETTE(0), 32, 31),
        }},
        {0, 4, {
            SPRITE_PLAIN_QUAD(SPRITE_TRANS, -32, 0, 64, 64, PAGE, PALETTE(0), 32, 32),
            SPRITE_PLAIN_QUAD(SPRITE_TRANS, 0, 0, 96, 64, PAGE, PALETTE(0), 32, 32),
            SPRITE_PLAIN_QUAD(SPRITE_TRANS, -32, 32, 64, 96, PAGE, PALETTE(0), 32, 31),
            SPRITE_PLAIN_QUAD(SPRITE_TRANS, 0, 32, 96, 96, PAGE, PALETTE(0), 32, 31),
        }},
        {0, 4, {
            SPRITE_PLAIN_QUAD(SPRITE_TRANS, -32, 0, 128, 64, PAGE, PALETTE(0), 32, 32),
            SPRITE_PLAIN_QUAD(SPRITE_TRANS, 0, 0, 160, 64, PAGE, PALETTE(0), 32, 32),
            SPRITE_PLAIN_QUAD(SPRITE_TRANS, -32, 32, 128, 96, PAGE, PALETTE(0), 32, 31),
            SPRITE_PLAIN_QUAD(SPRITE_TRANS, 0, 32, 160, 96, PAGE, PALETTE(0), 32, 31),
        }},
        {0, 4, {
            SPRITE_PLAIN_QUAD(SPRITE_TRANS, -32, 0, 192, 64, PAGE, PALETTE(0), 32, 32),
            SPRITE_PLAIN_QUAD(SPRITE_TRANS, 0, 0, 224, 64, PAGE, PALETTE(0), 31, 32),
            SPRITE_PLAIN_QUAD(SPRITE_TRANS, -32, 32, 192, 96, PAGE, PALETTE(0), 32, 31),
            SPRITE_PLAIN_QUAD(SPRITE_TRANS, 0, 32, 224, 96, PAGE, PALETTE(0), 31, 31),
        }},
    },
};

SpriteRenderDesc g_MagicPuff = {(SpriteAnim*)&s_PuffAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
