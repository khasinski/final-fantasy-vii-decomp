//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect kona, after its pictures and models.
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)

extern s32 g_KonaRingModel[];

// g_MagicOrbFrameCount is its number of frames.
static SPRITE_ANIM(16) s_OrbAnim = {
    SPRITE_ANIM_MARK, 16, {
        SPRITE_ROW_64(SPRITE_TRANS, 0, PAGE(1, 768, 0), getClut(128, 480)),
        SPRITE_ROW_64(SPRITE_TRANS, 1, PAGE(1, 768, 0), getClut(128, 480)),
        SPRITE_ROW_64(SPRITE_TRANS, 2, PAGE(1, 768, 0), getClut(128, 480)),
        SPRITE_ROW_64(SPRITE_TRANS, 3, PAGE(1, 768, 0), getClut(128, 480)),
    },
};

// g_MagicMoonFrameCount is its number of frames.
static SPRITE_ANIM(8) s_MoonAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_ROW_32(SPRITE_TRANS | SPRITE_PALETTE(5), 2, PAGE(1, 640, 256), getClut(112, 485)),
    },
};

static SPRITE_ANIM(8) s_PuffAnim0 = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_ROW_32(SPRITE_TRANS, 0, PAGE(1, 896, 0), getClut(128, 482)),
    },
};

static SPRITE_ANIM(12) s_PuffAnim1 = {
    SPRITE_ANIM_MARK, 12, {
        SPRITE_ROW_64(SPRITE_TRANS, 0, PAGE(1, 832, 0), getClut(128, 481)),
        SPRITE_ROW_64(SPRITE_TRANS, 1, PAGE(1, 832, 0), getClut(128, 481)),
        SPRITE_ROW_64(SPRITE_TRANS, 2, PAGE(1, 832, 0), getClut(128, 481)),
    },
};

s16 g_MagicFlashDone = 0;
s16 g_MagicFlashLevel = 0;
SpriteRenderDesc g_MagicPuff = {0, {128, 128, 128, SPRITE_POLY}};
SpriteAnim* g_MagicPuffFrames[2] = {(SpriteAnim*)&s_PuffAnim0, (SpriteAnim*)&s_PuffAnim1};
ModelRenderDesc g_MagicRing = {
    g_KonaRingModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 128, TPAGE(0, 1, 0, 0), 0,
};
SVECTOR g_MagicRingRotation = {-0x400, 0, 0};
SpriteRenderDesc g_MagicOrb = {(SpriteAnim*)&s_OrbAnim, {128, 128, 128, SPRITE_POLY}};
SpriteRenderDesc g_MagicMoon = {(SpriteAnim*)&s_MoonAnim, {128, 128, 128, SPRITE_POLY}};
