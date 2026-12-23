//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect geki1, after its pictures and models.
#include "../magic/effect_data.h"
#include "../magic/debris_anim.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)

extern s32 g_Geki1SpikeModel[];

static SPRITE_ANIM(12) s_SequenceAnim0 = {
    SPRITE_ANIM_MARK, 12, {
        SPRITE_ROW_64(SPRITE_TRANS, 0, PAGE(1, 832, 0), getClut(128, 482)),
        SPRITE_ROW_64(SPRITE_TRANS, 1, PAGE(1, 832, 0), getClut(128, 482)),
        SPRITE_ROW_64(SPRITE_TRANS, 2, PAGE(1, 832, 0), getClut(128, 482)),
    },
};

static SPRITE_ANIM(8) s_SequenceAnim1 = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 0, 0, PAGE(1, 768, 256), getClut(112, 504), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 32, 0, PAGE(1, 768, 256), getClut(112, 504), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 64, 0, PAGE(1, 768, 256), getClut(112, 504), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 96, 0, PAGE(1, 768, 256), getClut(112, 504), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 128, 0, PAGE(1, 768, 256), getClut(112, 504), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 160, 0, PAGE(1, 768, 256), getClut(112, 504), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 192, 0, PAGE(1, 768, 256), getClut(112, 504), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 224, 0, PAGE(1, 768, 256), getClut(112, 504), 32, 31, 32, 31),
    },
};

static SPRITE_ANIM(20) s_DebrisAnim = DEBRIS_ANIM(0, 4, 0, PAGE(1, 768, 0), getClut(128, 481));

// g_MagicImpactExactFrameCount is its number of frames.
static SPRITE_ANIM(8) s_ImpactExactAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_ROW_32(SPRITE_TRANS | SPRITE_PALETTE(8), 5, PAGE(1, 640, 256), getClut(112, 488)),
    },
};

SpriteRenderDesc g_MagicSequence = {0, {128, 128, 128, SPRITE_POLY}};
SpriteAnim* g_MagicAnimations[] = {(SpriteAnim*)&s_SequenceAnim0, (SpriteAnim*)&s_SequenceAnim1};
SpriteRenderDesc g_MagicImpactExact = {(SpriteAnim*)&s_ImpactExactAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
SpriteRenderDesc g_MagicDebris = {(SpriteAnim*)&s_DebrisAnim, {128, 128, 128, SPRITE_POLY}};
SVECTOR g_MagicSpikeRotation = {0x400, -0x400, 0};
ModelRenderDesc g_MagicSpike = {g_Geki1SpikeModel, MODEL_SEMI_TRANS | MODEL_NO_CULL, 0, 128, TPAGE(0, 1, 0, 0), 0};
