//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect graviga1, after its pictures and models.
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)
#define PALETTE(row) getClut(128, 482 + (row))

static SPRITE_ANIM(5) s_FlareAnim = {
    SPRITE_ANIM_MARK, 5, {
        SPRITE_PLAIN_FRAME(SPRITE_TRANS, -32, -32, 0, 0, PAGE(2, 960, 0), PALETTE(2), 64, 63),
        SPRITE_PLAIN_FRAME(SPRITE_TRANS, -24, -24, 64, 0, PAGE(2, 960, 0), PALETTE(2), 48, 48),
        SPRITE_PLAIN_FRAME(SPRITE_TRANS, -24, -24, 120, 0, PAGE(2, 960, 0), PALETTE(2), 48, 48),
        SPRITE_PLAIN_FRAME(SPRITE_TRANS, -16, -16, 168, 8, PAGE(2, 960, 0), PALETTE(2), 32, 32),
        SPRITE_PLAIN_FRAME(SPRITE_TRANS, -16, -16, 200, 8, PAGE(2, 960, 0), PALETTE(2), 32, 32),
    },
};

static SPRITE_ANIM(12) s_HaloAnim = {
    SPRITE_ANIM_MARK, 12, {
        SPRITE_PLAIN_CELL(128, SPRITE_TRANS, 0, 0, PAGE(1, 768, 0), PALETTE(0)),
        SPRITE_PLAIN_CELL(128, SPRITE_TRANS, 1, 0, PAGE(1, 768, 0), PALETTE(0)),
        SPRITE_PLAIN_CELL(128, SPRITE_TRANS, 0, 1, PAGE(1, 768, 0), PALETTE(0)),
        SPRITE_PLAIN_CELL(128, SPRITE_TRANS, 1, 1, PAGE(1, 768, 0), PALETTE(0)),
        SPRITE_PLAIN_CELL(128, SPRITE_TRANS, 0, 0, PAGE(1, 832, 0), PALETTE(0)),
        SPRITE_PLAIN_CELL(128, SPRITE_TRANS, 1, 0, PAGE(1, 832, 0), PALETTE(0)),
        SPRITE_PLAIN_CELL(128, SPRITE_TRANS, 0, 1, PAGE(1, 832, 0), PALETTE(0)),
        SPRITE_PLAIN_CELL(128, SPRITE_TRANS, 1, 1, PAGE(1, 832, 0), PALETTE(0)),
        SPRITE_PLAIN_CELL(128, SPRITE_TRANS, 0, 0, PAGE(1, 896, 0), PALETTE(0)),
        SPRITE_PLAIN_CELL(128, SPRITE_TRANS, 1, 0, PAGE(1, 896, 0), PALETTE(0)),
        SPRITE_PLAIN_CELL(128, SPRITE_TRANS, 0, 1, PAGE(1, 896, 0), PALETTE(0)),
        SPRITE_PLAIN_CELL(128, SPRITE_TRANS, 1, 1, PAGE(1, 896, 0), PALETTE(0)),
    },
};

SpriteRenderDesc g_MagicFlare = {(SpriteAnim*)&s_FlareAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
BattleSpriteDesc g_MagicGlow = {
    -64, -64, 0, 64, 127, 127, 128, 128, 128, SPRITE_POLY_TRANS, TPAGE(0, 2, 960, 0), getClut(128, 483),
};
BattleSpriteDesc g_MagicSpark = {
    -16, -16, 128, 64, 31, 31, 128, 128, 128, SPRITE_POLY_TRANS, TPAGE(0, 1, 960, 0), getClut(128, 485),
};
SpriteRenderDesc g_MagicHalo = {(SpriteAnim*)&s_HaloAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
