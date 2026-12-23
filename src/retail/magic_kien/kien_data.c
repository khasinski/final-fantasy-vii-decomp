//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect kien, after its pictures and models.
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)
#define PALETTE(row) getClut(128, 480 + (row))

extern s32 g_KienBladeModel[];

static SPRITE_ANIM(6) s_SpriteAnim0 = {
    SPRITE_ANIM_MARK, 6, {
        SPRITE_PLAIN_ROW_64(SPRITE_TRANS, 0, PAGE(1, 768, 0), PALETTE(0)),
        SPRITE_PLAIN_CELL(64, SPRITE_TRANS, 0, 1, PAGE(1, 768, 0), PALETTE(0)),
        SPRITE_PLAIN_CELL(64, SPRITE_TRANS, 1, 1, PAGE(1, 768, 0), PALETTE(0)),
    },
};

static SPRITE_ANIM(6) s_SpriteAnim1 = {
    SPRITE_ANIM_MARK, 6, {
        SPRITE_PLAIN_ROW_64(SPRITE_FLIP_V | SPRITE_TRANS, 0, PAGE(1, 768, 0), PALETTE(0)),
        SPRITE_PLAIN_CELL(64, SPRITE_FLIP_V | SPRITE_TRANS, 0, 1, PAGE(1, 768, 0), PALETTE(0)),
        SPRITE_PLAIN_CELL(64, SPRITE_FLIP_V | SPRITE_TRANS, 1, 1, PAGE(1, 768, 0), PALETTE(0)),
    },
};

static SPRITE_ANIM(6) s_SpriteAnim2 = {
    SPRITE_ANIM_MARK, 6, {
        SPRITE_PLAIN_ROW_64(SPRITE_TRANS, 2, PAGE(1, 768, 0), PALETTE(0)),
        SPRITE_PLAIN_CELL(64, SPRITE_TRANS, 0, 3, PAGE(1, 768, 0), PALETTE(0)),
        SPRITE_PLAIN_CELL(64, SPRITE_TRANS, 1, 3, PAGE(1, 768, 0), PALETTE(0)),
    },
};

static SPRITE_ANIM(6) s_SpriteAnim3 = {
    SPRITE_ANIM_MARK, 6, {
        SPRITE_PLAIN_ROW_64(SPRITE_FLIP_U | SPRITE_TRANS, 2, PAGE(1, 768, 0), PALETTE(0)),
        SPRITE_PLAIN_CELL(64, SPRITE_FLIP_U | SPRITE_TRANS, 0, 3, PAGE(1, 768, 0), PALETTE(0)),
        SPRITE_PLAIN_CELL(64, SPRITE_FLIP_U | SPRITE_TRANS, 1, 3, PAGE(1, 768, 0), PALETTE(0)),
    },
};

static SPRITE_ANIM(6) s_SpriteAnim4 = {
    SPRITE_ANIM_MARK, 6, {
        SPRITE_PLAIN_ROW_64(SPRITE_TRANS, 0, PAGE(1, 832, 0), PALETTE(0)),
        SPRITE_PLAIN_CELL(64, SPRITE_TRANS, 0, 1, PAGE(1, 832, 0), PALETTE(0)),
        SPRITE_PLAIN_CELL(64, SPRITE_TRANS, 1, 1, PAGE(1, 832, 0), PALETTE(0)),
    },
};

static SPRITE_ANIM(6) s_SpriteAnim5 = {
    SPRITE_ANIM_MARK, 6, {
        SPRITE_PLAIN_ROW_64(SPRITE_FLIP_U | SPRITE_TRANS, 0, PAGE(1, 832, 0), PALETTE(0)),
        SPRITE_PLAIN_CELL(64, SPRITE_FLIP_U | SPRITE_TRANS, 0, 1, PAGE(1, 832, 0), PALETTE(0)),
        SPRITE_PLAIN_CELL(64, SPRITE_FLIP_U | SPRITE_TRANS, 1, 1, PAGE(1, 832, 0), PALETTE(0)),
    },
};

// g_MagicSlashFrameCount is its number of frames.
static SPRITE_ANIM(8) s_SlashAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_PLAIN_ROW_64(SPRITE_TRANS, 2, PAGE(1, 832, 0), PALETTE(1)),
        SPRITE_PLAIN_ROW_64(SPRITE_TRANS, 3, PAGE(1, 832, 0), PALETTE(1)),
    },
};

MATRIX g_MagicSlashMatrix = {0};
SpriteRenderDesc g_MagicSlash = {(SpriteAnim*)&s_SlashAnim, {96, 96, 96, SPRITE_POLY}};
SpriteAnim* g_MagicAnimations[6] = {
    (SpriteAnim*)&s_SpriteAnim0,
    (SpriteAnim*)&s_SpriteAnim1,
    (SpriteAnim*)&s_SpriteAnim2,
    (SpriteAnim*)&s_SpriteAnim3,
    (SpriteAnim*)&s_SpriteAnim4,
    (SpriteAnim*)&s_SpriteAnim5,
};
SpriteRenderDesc g_MagicSequence = {(SpriteAnim*)&s_SpriteAnim1, {128, 128, 128, SPRITE_POLY}};
s16 g_MagicBladeLevel = 0;
ModelRenderDesc g_MagicBlade = {g_KienBladeModel, 0, 0, 0, TPAGE(0, 1, 0, 0), 0};
