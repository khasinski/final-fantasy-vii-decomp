//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect mizu, after its pictures and models.
#if defined(RETAIL_JP) == defined(JP_PLACE) // the first release has mizu_data_jp.c
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)

extern s32 g_MizuJetModel[];

static SPRITE_ANIM(12) s_SplashAnim0 = {
    SPRITE_ANIM_MARK, 12, {
        SPRITE_ROW_64(SPRITE_TRANS, 0, PAGE(1, 832, 0), getClut(128, 481)),
        SPRITE_ROW_64(SPRITE_TRANS, 1, PAGE(1, 832, 0), getClut(128, 481)),
        SPRITE_ROW_64(SPRITE_TRANS, 2, PAGE(1, 832, 0), getClut(128, 481)),
    },
};

static struct {
    s32 mark;
    s32 frameCount;
    SPRITE_FRAME_OF(1) frame0;
    SPRITE_FRAME_OF(4) frame1to3[3];
    SPRITE_FRAME_OF(6) frame4;
    SPRITE_FRAME_OF(10) frame5;
} s_SplashAnim1 = {
#include "../magic/anim_star_6.h"
};

SpriteRenderDesc g_MagicSplash = {0, {128, 128, 128, SPRITE_POLY}};
SpriteAnim* g_MagicSplashFrames[2] = {(SpriteAnim*)&s_SplashAnim0, (SpriteAnim*)&s_SplashAnim1};
ModelRenderDesc g_MagicJet = {g_MizuJetModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
VECTOR g_MagicJetScale = {0x2000, 0, 0x2000};
SVECTOR g_MagicJetRotation = {-0x400, 0, 0};
s16 g_MagicJetFrame = 1;
#endif
