//! PSYQ=3.3 CC1=2.6.3
// Animations, descriptors and settings of the effect toboe.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 768, 0)
#define PALETTE(row) getClut(128, 480 + (row))

extern s32 g_ToboeRingModel[];
extern s32 g_ToboePulseModel[];

static SPRITE_ANIM(1) s_StarAnim = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 0, 0, PAGE, PALETTE(0), 64, 64, 64, 64),
    },
};

SpriteRenderDesc g_MagicStar = {(SpriteAnim*)&s_StarAnim, {128, 128, 128, SPRITE_POLY}};
ModelRenderDesc g_MagicRing = {
    g_ToboeRingModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
SVECTOR g_MagicRingRotation = {0x400, 0, 0};
ModelRenderDesc g_MagicPulseModel = {
    g_ToboePulseModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 128, TPAGE(0, 1, 0, 0), 0,
};
SVECTOR g_MagicPulseRotation = {-0x400, 0, 0};
