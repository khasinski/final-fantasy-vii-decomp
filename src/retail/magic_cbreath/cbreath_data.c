//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect cbreath, after its pictures and models.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 960, 0)
#define PALETTE(row) getClut(128, 482 + (row))

extern s32 g_CbreathTubeModel[];
extern s32 g_CbreathRingModel[];

// g_MagicImpactFrameCount is its number of frames.
static SPRITE_ANIM(16) s_ImpactAnim = {
    SPRITE_ANIM_MARK, 16, {
        SPRITE_ROW_64(SPRITE_TRANS, 0, PAGE, PALETTE(0)),
        SPRITE_ROW_64(SPRITE_TRANS, 1, PAGE, PALETTE(0)),
        SPRITE_ROW_64(SPRITE_TRANS, 2, PAGE, PALETTE(0)),
        SPRITE_ROW_64(SPRITE_TRANS, 3, PAGE, PALETTE(0)),
    },
};

SpriteRenderDesc g_MagicImpact = {(SpriteAnim*)&s_ImpactAnim, {128, 128, 128, SPRITE_POLY}};
u16 g_MagicTubeShade = 0;
VECTOR g_MagicTubeScale = {0x1A00, 0x1000, 0x1A00};
ModelRenderDesc g_MagicTube = {g_CbreathTubeModel, MODEL_SEMI_TRANS | MODEL_NO_CULL, 0, 128, TPAGE(0, 1, 0, 0), 0};
s16 g_MagicRingShade = 0;
ModelRenderDesc g_MagicRing = {
    g_CbreathRingModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 128, TPAGE(0, 1, 0, 0), 0,
};
