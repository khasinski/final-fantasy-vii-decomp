//! PSYQ=3.3 CC1=2.6.3
// Animations and descriptors of the effect southern.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 960, 0)
#define PALETTE(row) getClut(128, 485 + (row))

extern s32 g_SouthernCrystalModel[];

static SPRITE_ANIM(1) s_FallingLightAnim = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 0, 0, PAGE, PALETTE(0), 64, 64, 64, 64),
    },
};

static SPRITE_ANIM(8) s_SpriteAnim0 = {
#include "../magic/anim_sprite_8.h"
};

static SPRITE_ANIM(12) s_SpriteAnim1 = {
#include "../magic/anim_sprite_12.h"
};

static SPRITE_ANIM(12) s_SpriteAnim2 = {
#include "../magic/anim_smoke_12.h"
};

static SPRITE_ANIM(12) s_SpriteAnim3 = {
#include "../magic/anim_smoke_12_2.h"
};

static SPRITE_ANIM(12) s_SpriteAnim4 = {
#include "../magic/anim_smoke_12_3.h"
};

static SPRITE_ANIM(16) s_SpriteAnim5 = {
#include "../magic/anim_orb_16.h"
};

SpriteRenderDesc g_MagicSequence = {0, {128, 128, 128, SPRITE_POLY}};
SpriteAnim* g_MagicAnimations[6] = {
    (SpriteAnim*)&s_SpriteAnim0,
    (SpriteAnim*)&s_SpriteAnim1,
    (SpriteAnim*)&s_SpriteAnim2,
    (SpriteAnim*)&s_SpriteAnim3,
    (SpriteAnim*)&s_SpriteAnim4,
    (SpriteAnim*)&s_SpriteAnim5,
};
ModelRenderDesc g_MagicBurst = {0, 0, 0, 0, TPAGE(0, 1, 0, 0), 0};
SpriteRenderDesc g_MagicFallingLight = {(SpriteAnim*)&s_FallingLightAnim, {96, 96, 96, SPRITE_POLY}};
ModelRenderDesc g_MagicCrystal = {g_SouthernCrystalModel, MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
