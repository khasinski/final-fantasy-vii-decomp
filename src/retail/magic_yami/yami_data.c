//! PSYQ=3.3 CC1=2.6.3
// Animations, descriptors and settings of the effect yami.
#include "../magic/effect_data.h"
#include "../magic/yami.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)

extern s32 g_YamiMouthModel[];
extern s32 g_YamiMouthModel2[];
extern s32 g_YamiMouthModel3[];
extern s32 g_YamiMouthModel4[];
extern s32 g_YamiMouthModel5[];
extern s32 g_YamiMouthModel6[];
extern s32 g_YamiMouthModel7[];
extern s32 g_YamiMouthModel8[];
extern s32 g_YamiMouthModel9[];
extern s32 g_YamiMouthModel10[];

// g_MagicOrbFrameCount is its number of frames.
static SPRITE_ANIM(3) s_OrbAnim = {
#include "../magic/anim_flame_3.h"
};

static SPRITE_ANIM(6) s_BreathAnim = {
    SPRITE_ANIM_MARK, 6, {
        SPRITE_CELL(32, SPRITE_TRANS, 0, 4, PAGE(1, 768, 0), getClut(128, 482)),
        SPRITE_CELL(32, SPRITE_TRANS, 1, 4, PAGE(1, 768, 0), getClut(128, 482)),
        SPRITE_CELL(32, SPRITE_TRANS, 2, 4, PAGE(1, 768, 0), getClut(128, 482)),
        SPRITE_CELL(32, SPRITE_TRANS, 3, 4, PAGE(1, 768, 0), getClut(128, 482)),
        SPRITE_CELL(32, SPRITE_TRANS, 4, 4, PAGE(1, 768, 0), getClut(128, 482)),
        SPRITE_CELL(32, SPRITE_TRANS, 5, 4, PAGE(1, 768, 0), getClut(128, 482)),
    },
};

// g_MagicPuffFrameCount is its number of frames.
static SPRITE_ANIM(16) s_PuffAnim = {
    SPRITE_ANIM_MARK, 16, {
        SPRITE_ROW_64(SPRITE_TRANS, 0, PAGE(2, 960, 0), getClut(128, 481)),
        SPRITE_ROW_64(SPRITE_TRANS, 1, PAGE(2, 960, 0), getClut(128, 481)),
        SPRITE_ROW_64(SPRITE_TRANS, 2, PAGE(2, 960, 0), getClut(128, 481)),
        SPRITE_ROW_64(SPRITE_TRANS, 3, PAGE(2, 960, 0), getClut(128, 481)),
    },
};

// g_MagicImpactExactFrameCount is its number of frames.
static SPRITE_ANIM(8) s_ImpactExactAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_ROW_32(SPRITE_FLIP_U | SPRITE_TRANS | SPRITE_PALETTE(3), 4, PAGE(1, 640, 256), getClut(112, 483)),
    },
};

SpriteRenderDesc g_MagicImpactExact = {(SpriteAnim*)&s_ImpactExactAnim, {96, 96, 96, SPRITE_POLY_TRANS}};
SpriteRenderDesc g_MagicPuff = {(SpriteAnim*)&s_PuffAnim, {16, 16, 16, SPRITE_POLY_TRANS}};
VECTOR g_MagicMouthScale = {0xC00, 0xC00, 0xC00};
ModelRenderDesc g_MagicMouth = {0, MODEL_DEPTH_CUE, 0, 128, TPAGE(0, 1, 0, 0), 0};
SpriteRenderDesc g_MagicOrb = {(SpriteAnim*)&s_OrbAnim, {128, 128, 128, SPRITE_POLY}};
SpriteRenderDesc g_MagicBreath = {(SpriteAnim*)&s_BreathAnim, {128, 128, 128, SPRITE_POLY}};
s32* g_MagicMouthModels[OPEN_FRAMES] = {
    g_YamiMouthModel, g_YamiMouthModel2, g_YamiMouthModel3, g_YamiMouthModel4, g_YamiMouthModel5, g_YamiMouthModel6,
    g_YamiMouthModel7, g_YamiMouthModel8, g_YamiMouthModel9, g_YamiMouthModel10,
};
