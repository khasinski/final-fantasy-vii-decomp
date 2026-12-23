//! PSYQ=3.3 CC1=2.6.3
// Animations, descriptors and settings of the effect rakuseki.
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)
#define PALETTE(row) getClut(128, 481 + (row))

extern s32 g_RakusekiPieceModel[];
extern s32 g_RakusekiPieceModel2[];
extern s32 g_RakusekiPieceModel3[];
extern s32 g_RakusekiPieceModel4[];
extern s32 g_RakusekiPieceModel5[];

// g_MagicImpactFrameCount is its number of frames.
static SPRITE_ANIM(8) s_ImpactAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 0, 0, PAGE(1, 832, 0), PALETTE(2), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 32, 0, PAGE(1, 832, 0), PALETTE(2), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 64, 0, PAGE(1, 832, 0), PALETTE(2), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 96, 0, PAGE(1, 832, 0), PALETTE(2), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 128, 0, PAGE(1, 832, 0), PALETTE(2), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 160, 0, PAGE(1, 832, 0), PALETTE(2), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 192, 0, PAGE(1, 832, 0), PALETTE(2), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 224, 0, PAGE(1, 832, 0), PALETTE(2), 32, 31, 32, 32),
    },
};

static SPRITE_ANIM(1) s_ShadowAnim = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 128, 0, PAGE(2, 768, 0), PALETTE(0), 64, 64, 64, 64),
    },
};

static SPRITE_ANIM(20) s_PebbleAnim = {
    SPRITE_ANIM_MARK, 20, {
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 0, 128, PAGE(1, 768, 0), PALETTE(1), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 16, 128, PAGE(1, 768, 0), PALETTE(1), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 32, 128, PAGE(1, 768, 0), PALETTE(1), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 48, 128, PAGE(1, 768, 0), PALETTE(1), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 64, 128, PAGE(1, 768, 0), PALETTE(1), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 80, 128, PAGE(1, 768, 0), PALETTE(1), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 96, 128, PAGE(1, 768, 0), PALETTE(1), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 112, 128, PAGE(1, 768, 0), PALETTE(1), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 0, 144, PAGE(1, 768, 0), PALETTE(1), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 16, 144, PAGE(1, 768, 0), PALETTE(1), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 32, 144, PAGE(1, 768, 0), PALETTE(1), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 48, 144, PAGE(1, 768, 0), PALETTE(1), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 64, 144, PAGE(1, 768, 0), PALETTE(1), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 80, 144, PAGE(1, 768, 0), PALETTE(1), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 96, 144, PAGE(1, 768, 0), PALETTE(1), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 112, 144, PAGE(1, 768, 0), PALETTE(1), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 0, 160, PAGE(1, 768, 0), PALETTE(1), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 32, 160, PAGE(1, 768, 0), PALETTE(1), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 64, 160, PAGE(1, 768, 0), PALETTE(1), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 96, 160, PAGE(1, 768, 0), PALETTE(1), 32, 32, 32, 32),
    },
};

SpriteRenderDesc g_MagicPebble = {(SpriteAnim*)&s_PebbleAnim, {128, 128, 128, SPRITE_POLY}};
SpriteRenderDesc g_MagicImpact = {(SpriteAnim*)&s_ImpactAnim, {128, 128, 128, SPRITE_POLY}};
VECTOR g_MagicPieceScale = {0x1800, 0x1800, 0x1800};
ModelRenderDesc g_MagicPiece = {g_RakusekiPieceModel, 0, 0, 128, TPAGE(0, 1, 0, 0), 0};
s32* g_MagicPieceModels[4] = {
    g_RakusekiPieceModel2, g_RakusekiPieceModel3, g_RakusekiPieceModel4, g_RakusekiPieceModel5,
};
SpriteRenderDesc g_MagicShadow = {(SpriteAnim*)&s_ShadowAnim, {128, 128, 128, SPRITE_POLY}};
