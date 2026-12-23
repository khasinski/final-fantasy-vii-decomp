//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect kaeru, after its pictures and models.
#include "../magic/effect_data.h"
#include "../magic/puff_anim.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)
#define PALETTE(row) getClut(128, 480 + (row))

static PuffAnim s_PuffAnim = PUFF_ANIM(SPRITE_TRANS, PAGE(1, 768, 0), PALETTE(0));

static SPRITE_ANIM_OF(1, 5) s_StarAnim = {
    SPRITE_ANIM_MARK, 1, {
        {0, 5, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -128, 32, 0, PAGE(1, 832, 0), PALETTE(1), 96, 96, 64, 64),
            SPRITE_QUAD(SPRITE_TRANS, -32, -64, 32, 64, PAGE(1, 832, 0), PALETTE(1), 96, 96, 64, 64),
            SPRITE_QUAD(SPRITE_TRANS, -64, 0, 0, 128, PAGE(1, 832, 0), PALETTE(1), 64, 64, 64, 64),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 64, 128, PAGE(1, 832, 0), PALETTE(1), 64, 64, 64, 64),
            SPRITE_QUAD(SPRITE_TRANS, -64, 64, 0, 192, PAGE(1, 832, 0), PALETTE(1), 96, 96, 64, 63),
        }},
    },
};

SpriteRenderDesc g_MagicPuff = {(SpriteAnim*)&s_PuffAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
SpriteRenderDesc g_MagicStar = {(SpriteAnim*)&s_StarAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
VECTOR g_MagicForward = {0, 0, -0x1000};
