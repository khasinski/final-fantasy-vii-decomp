//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect hakugek2, after its pictures and models.
#if defined(RETAIL_JP) == defined(JP_PLACE) // the first release has hakugek2_data_jp.c
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)
#define PALETTE(row) getClut(128, 481 + (row))

extern s32 g_Hakugek2RingModel[];

static SPRITE_ANIM(3) s_ShardAnim2 = {
    SPRITE_ANIM_MARK, 3, {
        SPRITE_CELL(32, 0, 4, 1, PAGE(1, 832, 0), PALETTE(2)),
        SPRITE_FRAME(0, -12, -12, 160, 32, PAGE(1, 832, 0), PALETTE(2), 24, 24, 24, 24),
        SPRITE_FRAME(0, -8, -8, 184, 32, PAGE(1, 832, 0), PALETTE(2), 16, 16, 16, 16),
    },
};

static SPRITE_ANIM(3) s_ShardAnim0 = {
    SPRITE_ANIM_MARK, 3, {
        SPRITE_FRAME(0, -12, -12, 128, 0, PAGE(1, 832, 0), PALETTE(1), 24, 24, 24, 24),
        SPRITE_FRAME(0, -8, -8, 152, 0, PAGE(1, 832, 0), PALETTE(1), 16, 16, 16, 16),
        SPRITE_FRAME(0, -8, -8, 168, 0, PAGE(1, 832, 0), PALETTE(1), 16, 16, 16, 16),
    },
};

// g_MagicGlintFrames is its number of frames.
static SPRITE_ANIM(8) s_GlintAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_FRAME(0, -24, -24, 8, 8, PAGE(1, 768, 0), PALETTE(0), 48, 48, 48, 48),
        SPRITE_FRAME(0, -24, -24, 72, 8, PAGE(1, 768, 0), PALETTE(0), 48, 48, 48, 48),
        SPRITE_FRAME(0, -24, -32, 8, 128, PAGE(1, 768, 0), PALETTE(0), 40, 40, 48, 48),
        SPRITE_FRAME(0, -24, -32, 72, 128, PAGE(1, 768, 0), PALETTE(0), 40, 40, 48, 48),
        SPRITE_FRAME(0, -24, -32, 8, 64, PAGE(1, 768, 0), PALETTE(0), 40, 40, 48, 48),
        SPRITE_FRAME(0, -24, -32, 72, 64, PAGE(1, 768, 0), PALETTE(0), 40, 40, 48, 48),
        SPRITE_FRAME(0, -24, -32, 8, 192, PAGE(1, 768, 0), PALETTE(0), 40, 40, 48, 48),
        SPRITE_FRAME(0, -24, -32, 72, 192, PAGE(1, 768, 0), PALETTE(0), 40, 40, 48, 48),
    },
};

SpriteRenderDesc g_MagicGlint = {(SpriteAnim*)&s_GlintAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
SpriteRenderDesc g_MagicShard = {0, {128, 128, 128, SPRITE_POLY_TRANS}};
SpriteAnim* g_MagicShardAnimations[3] = {
    (SpriteAnim*)&s_ShardAnim0,
    (SpriteAnim*)&s_ShardAnim0,
    (SpriteAnim*)&s_ShardAnim2,
};
ModelRenderDesc g_MagicRing = {
    g_Hakugek2RingModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 128, TPAGE(0, 1, 0, 0), 0,
};
ModelRenderDesc g_MagicBurst = {0, 0, 0, 128, TPAGE(0, 1, 0, 0), 0};
s16 g_MagicRingWidths[5] = {0x600, 0xA00, 0xD00, 0xF00, 0x1000};
#endif
