//! PSYQ=3.3 CC1=2.6.3
// Animations, descriptors and settings of the effect yu_waku.
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)
#define PALETTE(row) getClut(128, 481 + (row))

extern s32 g_YuWakuHeartModel[];
extern s32 g_YuWakuHeartModel2[];
extern s32 g_YuWakuHeartModel3[];
extern s32 g_YuWakuHeartModel4[];
extern s32 g_YuWakuHeartModel5[];
extern s32 g_YuWakuHeartModel6[];
extern s32 g_YuWakuHeartModel7[];

static SPRITE_ANIM(6) s_BubbleAnim0 = {
    SPRITE_ANIM_MARK, 6, {
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 0, 16, PAGE(1, 960, 0), PALETTE(2), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 16, 16, PAGE(1, 960, 0), PALETTE(2), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 32, 16, PAGE(1, 960, 0), PALETTE(2), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 48, 16, PAGE(1, 960, 0), PALETTE(2), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 64, 16, PAGE(1, 960, 0), PALETTE(2), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 80, 16, PAGE(1, 960, 0), PALETTE(2), 16, 16, 16, 16),
    },
};

static SPRITE_ANIM(6) s_BubbleAnim1 = {
    SPRITE_ANIM_MARK, 6, {
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 0, 32, PAGE(1, 960, 0), PALETTE(3), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 16, 32, PAGE(1, 960, 0), PALETTE(3), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 32, 32, PAGE(1, 960, 0), PALETTE(3), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 48, 32, PAGE(1, 960, 0), PALETTE(3), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 64, 32, PAGE(1, 960, 0), PALETTE(3), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 80, 32, PAGE(1, 960, 0), PALETTE(3), 16, 16, 16, 16),
    },
};

static SPRITE_ANIM(6) s_BubbleAnim2 = {
    SPRITE_ANIM_MARK, 6, {
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 0, 48, PAGE(1, 960, 0), PALETTE(4), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 16, 48, PAGE(1, 960, 0), PALETTE(4), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 32, 48, PAGE(1, 960, 0), PALETTE(4), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 48, 48, PAGE(1, 960, 0), PALETTE(4), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 64, 48, PAGE(1, 960, 0), PALETTE(4), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 80, 48, PAGE(1, 960, 0), PALETTE(4), 16, 16, 16, 16),
    },
};

static SPRITE_ANIM(6) s_BubbleAnim3 = {
    SPRITE_ANIM_MARK, 6, {
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 0, 64, PAGE(1, 960, 0), PALETTE(5), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 16, 64, PAGE(1, 960, 0), PALETTE(5), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 32, 64, PAGE(1, 960, 0), PALETTE(5), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 48, 64, PAGE(1, 960, 0), PALETTE(5), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 64, 64, PAGE(1, 960, 0), PALETTE(5), 16, 16, 16, 16),
        SPRITE_FRAME(SPRITE_TRANS, -8, -8, 80, 64, PAGE(1, 960, 0), PALETTE(5), 16, 16, 16, 16),
    },
};

// g_MagicSparkFrameCount is its number of frames.
static SPRITE_ANIM(16) s_SparkAnim = {
    SPRITE_ANIM_MARK, 16, {
        SPRITE_FRAME(SPRITE_TRANS, -24, -24, 0, 0, PAGE(1, 896, 0), PALETTE(0), 48, 48, 48, 48),
        SPRITE_FRAME(SPRITE_TRANS, -24, -24, 48, 0, PAGE(1, 896, 0), PALETTE(0), 48, 48, 48, 48),
        SPRITE_FRAME(SPRITE_TRANS, -24, -24, 96, 0, PAGE(1, 896, 0), PALETTE(0), 48, 48, 48, 48),
        SPRITE_FRAME(SPRITE_TRANS, -24, -24, 144, 0, PAGE(1, 896, 0), PALETTE(0), 48, 48, 48, 48),
        SPRITE_FRAME(SPRITE_TRANS, -24, -24, 0, 48, PAGE(1, 896, 0), PALETTE(0), 48, 48, 48, 48),
        SPRITE_FRAME(SPRITE_TRANS, -24, -24, 48, 48, PAGE(1, 896, 0), PALETTE(0), 48, 48, 48, 48),
        SPRITE_FRAME(SPRITE_TRANS, -24, -24, 96, 48, PAGE(1, 896, 0), PALETTE(0), 48, 48, 48, 48),
        SPRITE_FRAME(SPRITE_TRANS, -24, -24, 144, 48, PAGE(1, 896, 0), PALETTE(0), 48, 48, 48, 48),
        SPRITE_FRAME(SPRITE_TRANS, -24, -24, 0, 96, PAGE(1, 896, 0), PALETTE(0), 48, 48, 48, 48),
        SPRITE_FRAME(SPRITE_TRANS, -24, -24, 48, 96, PAGE(1, 896, 0), PALETTE(0), 48, 48, 48, 48),
        SPRITE_FRAME(SPRITE_TRANS, -24, -24, 96, 96, PAGE(1, 896, 0), PALETTE(0), 48, 48, 48, 48),
        SPRITE_FRAME(SPRITE_TRANS, -24, -24, 144, 96, PAGE(1, 896, 0), PALETTE(0), 48, 48, 48, 48),
        SPRITE_FRAME(SPRITE_TRANS, -24, -24, 0, 144, PAGE(1, 896, 0), PALETTE(0), 48, 48, 48, 48),
        SPRITE_FRAME(SPRITE_TRANS, -24, -24, 48, 144, PAGE(1, 896, 0), PALETTE(0), 48, 48, 48, 48),
        SPRITE_FRAME(SPRITE_TRANS, -24, -24, 96, 144, PAGE(1, 896, 0), PALETTE(0), 48, 48, 48, 48),
        SPRITE_FRAME(SPRITE_TRANS, -24, -24, 144, 144, PAGE(1, 896, 0), PALETTE(0), 48, 48, 48, 48),
    },
};

SpriteRenderDesc g_MagicSpark = {(SpriteAnim*)&s_SparkAnim, {64, 64, 64, SPRITE_POLY}};
SpriteRenderDesc g_MagicBubble = {0, {128, 128, 128, SPRITE_POLY}};
SpriteAnim* g_MagicBubbleFrames[4] = {
    (SpriteAnim*)&s_BubbleAnim0,
    (SpriteAnim*)&s_BubbleAnim1,
    (SpriteAnim*)&s_BubbleAnim2,
    (SpriteAnim*)&s_BubbleAnim3,
};
SpriteRenderDesc g_MagicDrop = {0, {128, 128, 128, SPRITE_POLY}};
SpriteAnim* g_MagicDropFrames[4] = {
    (SpriteAnim*)&s_BubbleAnim0,
    (SpriteAnim*)&s_BubbleAnim1,
    (SpriteAnim*)&s_BubbleAnim2,
    (SpriteAnim*)&s_BubbleAnim3,
};
ModelRenderDesc g_MagicHeart = {0, 0, 0, 0, TPAGE(0, 1, 0, 0), 0};
s32* g_MagicHeartModels[7] = {
    g_YuWakuHeartModel, g_YuWakuHeartModel2, g_YuWakuHeartModel3, g_YuWakuHeartModel4, g_YuWakuHeartModel5,
    g_YuWakuHeartModel6, g_YuWakuHeartModel7,
};
