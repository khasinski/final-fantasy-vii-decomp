//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect berserk, after its pictures and models.
#include "../magic/effect_data.h"
#include "../magic/effect_prims.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)
#define PALETTE(row) getClut(128, 481 + (row))

extern s32 g_BerserkFlameModel[];

// MagicDrawFace and MagicDrawSteam reach these two by their distance from g_MagicTexture.
static SPRITE_ANIM_OF(4, 4) s_FaceAnim = {
    SPRITE_ANIM_MARK, 4, {
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -128, -128, 0, 0, PAGE(1, 960, 0), PALETTE(1), 128, 128, 128, 128),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_TRANS, 0, -128, 128, 128, PAGE(1, 960, 0), PALETTE(1), 128, 127, 128,
                127),
            SPRITE_QUAD(SPRITE_FLIP_V | SPRITE_TRANS, -128, 0, 128, 0, PAGE(1, 960, 0), PALETTE(1), 128, 127, 128, 128),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, 0, 0, 0, 128, PAGE(1, 960, 0), PALETTE(1), 128,
                128, 128, 127),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -128, -128, 128, 0, PAGE(1, 960, 0), PALETTE(1), 128, 127, 128, 128),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_TRANS, 0, -128, 0, 0, PAGE(1, 960, 0), PALETTE(1), 128, 128, 128, 128),
            SPRITE_QUAD(SPRITE_FLIP_V | SPRITE_TRANS, -128, 0, 0, 128, PAGE(1, 960, 0), PALETTE(1), 128, 128, 128, 127),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, 0, 0, 128, 128, PAGE(1, 960, 0), PALETTE(1), 128,
                127, 128, 127),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -128, -128, 0, 128, PAGE(1, 960, 0), PALETTE(1), 128, 128, 128, 127),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_TRANS, 0, -128, 128, 0, PAGE(1, 960, 0), PALETTE(1), 128, 127, 128, 128),
            SPRITE_QUAD(SPRITE_FLIP_V | SPRITE_TRANS, -128, 0, 128, 128, PAGE(1, 960, 0), PALETTE(1), 128, 127, 128,
                127),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, 0, 0, 0, 0, PAGE(1, 960, 0), PALETTE(1), 128, 128,
                128, 128),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -128, -128, 128, 128, PAGE(1, 960, 0), PALETTE(1), 128, 127, 128, 127),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_TRANS, 0, -128, 0, 128, PAGE(1, 960, 0), PALETTE(1), 128, 128, 128, 127),
            SPRITE_QUAD(SPRITE_FLIP_V | SPRITE_TRANS, -128, 0, 0, 0, PAGE(1, 960, 0), PALETTE(1), 128, 128, 128, 128),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, 0, 0, 128, 0, PAGE(1, 960, 0), PALETTE(1), 128,
                127, 128, 128),
        }},
    },
};

static SPRITE_ANIM(14) s_SteamAnim = {
    SPRITE_ANIM_MARK, 14, {
        SPRITE_ROW_64(SPRITE_TRANS, 0, PAGE(1, 896, 0), PALETTE(0)),
        SPRITE_ROW_64(SPRITE_TRANS, 1, PAGE(1, 896, 0), PALETTE(0)),
        SPRITE_ROW_64(SPRITE_TRANS, 2, PAGE(1, 896, 0), PALETTE(0)),
        SPRITE_CELL(64, SPRITE_TRANS, 0, 3, PAGE(1, 896, 0), PALETTE(0)),
        SPRITE_CELL(64, SPRITE_TRANS, 1, 3, PAGE(1, 896, 0), PALETTE(0)),
    },
};

ModelRenderDesc g_MagicFlame = {g_BerserkFlameModel, MODEL_SEMI_TRANS | MODEL_PRIM_TPAGE, 0, 128, TPAGE(0, 1, 0, 0), 0};
