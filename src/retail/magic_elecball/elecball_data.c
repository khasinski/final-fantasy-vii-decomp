//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect elecball, after its pictures and models.
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)
#define PALETTE(row) getClut(128, 482 + (row))

static SPRITE_ANIM(5) s_BallAnim = {
    SPRITE_ANIM_MARK, 5, {
        SPRITE_CELL(64, SPRITE_TRANS, 0, 0, PAGE(1, 960, 0), PALETTE(2)),
        SPRITE_FRAME(SPRITE_TRANS, -24, -24, 64, 0, PAGE(1, 960, 0), PALETTE(2), 48, 48, 48, 48),
        SPRITE_FRAME(SPRITE_TRANS, -24, -24, 120, 0, PAGE(1, 960, 0), PALETTE(2), 48, 48, 48, 48),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 168, 8, PAGE(1, 960, 0), PALETTE(2), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 200, 8, PAGE(1, 960, 0), PALETTE(2), 32, 32, 32, 32),
    },
};

static SPRITE_ANIM(12) s_BallSparksAnim = {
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

SpriteRenderDesc g_MagicBall = {(SpriteAnim*)&s_BallAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
BattleSpriteDesc g_MagicBallGlow = {
    -64, -64, 0, 64, 127, 127, 128, 128, 128, SPRITE_POLY_TRANS, TPAGE(0, 1, 960, 0), getClut(128, 483),
};
BattleSpriteDesc g_MagicBallRing = {
    -16, -16, 128, 64, 31, 31, 128, 128, 128, SPRITE_POLY_TRANS, TPAGE(0, 1, 960, 0), getClut(128, 485),
};
SpriteRenderDesc g_MagicBallSparks = {(SpriteAnim*)&s_BallSparksAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
SpriteRenderDesc g_MagicCharge = {(SpriteAnim*)&s_BallSparksAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
