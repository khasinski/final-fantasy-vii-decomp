//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect gravide, after its pictures and models.
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)
#define PALETTE(row) getClut(128, 482 + (row))

static SPRITE_ANIM(5) s_OrbAnim = {
    SPRITE_ANIM_MARK, 5, {
        SPRITE_PLAIN_CELL(64, SPRITE_TRANS, 0, 0, PAGE(2, 960, 0), PALETTE(2)),
        SPRITE_PLAIN_FRAME(SPRITE_TRANS, -24, -24, 64, 0, PAGE(2, 960, 0), PALETTE(2), 48, 48),
        SPRITE_PLAIN_FRAME(SPRITE_TRANS, -24, -24, 120, 0, PAGE(2, 960, 0), PALETTE(2), 48, 48),
        SPRITE_PLAIN_FRAME(SPRITE_TRANS, -16, -16, 168, 8, PAGE(2, 960, 0), PALETTE(2), 32, 32),
        SPRITE_PLAIN_FRAME(SPRITE_TRANS, -16, -16, 200, 8, PAGE(2, 960, 0), PALETTE(2), 32, 32),
    },
};

static SPRITE_ANIM(2) s_DomeAnim = {
    SPRITE_ANIM_MARK, 2, {
        SPRITE_PLAIN_FRAME(SPRITE_TRANS, -56, -56, 0, 64, PAGE(2, 960, 0), PALETTE(1), 112, 112),
        SPRITE_PLAIN_FRAME(SPRITE_TRANS, -56, -56, 112, 64, PAGE(2, 960, 0), PALETTE(1), 112, 112),
    },
};

static SPRITE_ANIM(12) s_FlashAnim = {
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

SpriteRenderDesc g_MagicOrb = {(SpriteAnim*)&s_OrbAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
SpriteRenderDesc g_MagicDome = {(SpriteAnim*)&s_DomeAnim, {128, 128, 128, SPRITE_POLY}, 1, 0};
SpriteRenderDesc g_MagicFlash = {(SpriteAnim*)&s_FlashAnim, {128, 128, 128, SPRITE_POLY}};
