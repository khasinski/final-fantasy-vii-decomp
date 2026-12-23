//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect awa, after its pictures and models.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 960, 0)
#define PALETTE(row) getClut(128, 480 + (row))

extern s32 g_AwaBeamModel[];

static SPRITE_ANIM(1) s_SparkAnim = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_CELL(64, SPRITE_TRANS, 0, 3, PAGE, PALETTE(0)),
    },
};

// g_MagicImpactFrameCount is its number of frames.
static SPRITE_ANIM(12) s_ImpactAnim = {
    SPRITE_ANIM_MARK, 12, {
        SPRITE_ROW_64(SPRITE_TRANS, 0, PAGE, PALETTE(1)),
        SPRITE_ROW_64(SPRITE_TRANS, 1, PAGE, PALETTE(1)),
        SPRITE_ROW_64(SPRITE_TRANS, 2, PAGE, PALETTE(1)),
    },
};

SpriteRenderDesc g_MagicImpact = {(SpriteAnim*)&s_ImpactAnim, {128, 128, 128, SPRITE_POLY}};
s16 g_MagicStreamLevel = 0;
s16 g_MagicStreamScale = 0xA00;
SpriteRenderDesc g_MagicSpark = {(SpriteAnim*)&s_SparkAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
u16 g_MagicBeamLevel = 0;
VECTOR g_MagicBeamScale = {0x1A00, 0x1000, 0x1A00};
ModelRenderDesc g_MagicBeam = {g_AwaBeamModel, MODEL_SEMI_TRANS, 0, 128, TPAGE(0, 1, 0, 0), 0};
