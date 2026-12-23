//! PSYQ=3.3 CC1=2.6.3
// Animations, descriptors and settings of the effect shower.
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)

extern s32 g_ShowerRingModel[];

// g_MagicOrbFrameCount is its number of frames.
static SPRITE_ANIM(16) s_OrbAnim = {
#include "../magic/anim_orb_16.h"
};

static SPRITE_ANIM(1) s_DropAnim = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 0, 64, PAGE(1, 896, 0), getClut(128, 483), 64, 64, 64, 64),
    },
};

static SPRITE_ANIM(1) s_MoonAnim = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 0, 0, PAGE(1, 896, 0), getClut(128, 482), 64, 64, 64, 64),
    },
};

static SPRITE_ANIM(8) s_SpriteAnim0 = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 0, 0, PAGE(1, 768, 256), getClut(112, 504), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 32, 0, PAGE(1, 768, 256), getClut(112, 504), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 64, 0, PAGE(1, 768, 256), getClut(112, 504), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 96, 0, PAGE(1, 768, 256), getClut(112, 504), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 128, 0, PAGE(1, 768, 256), getClut(112, 504), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 160, 0, PAGE(1, 768, 256), getClut(112, 504), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 192, 0, PAGE(1, 768, 256), getClut(112, 504), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 224, 0, PAGE(1, 768, 256), getClut(112, 504), 32, 31, 32, 32),
    },
};

static SPRITE_ANIM(12) s_SpriteAnim1 = {
#include "../magic/anim_sprite_12.h"
};

SpriteRenderDesc g_MagicSequence = {0, {128, 128, 128, SPRITE_POLY}};
SpriteAnim* g_MagicAnimations[2] = {(SpriteAnim*)&s_SpriteAnim0, (SpriteAnim*)&s_SpriteAnim1};
SpriteRenderDesc g_MagicDrop = {(SpriteAnim*)&s_DropAnim, {128, 128, 128, SPRITE_POLY}};
ModelRenderDesc g_MagicRing = {
    g_ShowerRingModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 128, TPAGE(0, 1, 0, 0), 0,
};
SVECTOR g_MagicRingRotation = {-0x400, 0, 0};
SpriteRenderDesc g_MagicOrb = {(SpriteAnim*)&s_OrbAnim, {128, 128, 128, SPRITE_POLY}};
SpriteRenderDesc g_MagicMoon = {(SpriteAnim*)&s_MoonAnim, {128, 128, 128, SPRITE_POLY}};
