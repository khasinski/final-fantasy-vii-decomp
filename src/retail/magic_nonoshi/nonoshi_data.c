//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect nonoshi, after its pictures and models.
#if defined(RETAIL_JP) == defined(JP_PLACE) // the first release has nonoshi_data_jp.c
#include "../magic/effect_data.h"
#include "../magic/nonoshi.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)

extern s32 g_NonoshiBlastModel[];
extern s32 g_NonoshiShardsModel[];
extern s32 g_NonoshiLetterModel1[];
extern s32 g_NonoshiLetterModel2[];
extern s32 g_NonoshiLetterModel3[];
extern s32 g_NonoshiLetterModel4[];

// g_MagicSmokeFrames is its number of frames.
static SPRITE_ANIM(8) s_SmokeAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_ROW_64(SPRITE_TRANS, 0, PAGE(1, 896, 0), getClut(128, 480)),
        SPRITE_ROW_64(SPRITE_TRANS, 1, PAGE(1, 896, 0), getClut(128, 480)),
    },
};

// g_MagicBattleImpactFrameCount is its number of frames.
static struct {
    s32 mark;
    s32 frameCount;
    SPRITE_FRAME_OF(1) frame0;
    SPRITE_FRAME_OF(4) frame1to3[3];
    SPRITE_FRAME_OF(6) frame4;
    SPRITE_FRAME_OF(10) frame5;
} s_BattleImpactAnim = {
#include "../magic/anim_star_6.h"
};

s16 g_MagicLettersDone = 0;
SpriteRenderDesc g_MagicBattleImpact = {(SpriteAnim*)&s_BattleImpactAnim, {128, 128, 128, SPRITE_POLY}};
SpriteRenderDesc g_MagicSmoke = {(SpriteAnim*)&s_SmokeAnim, {128, 128, 128, SPRITE_POLY}};
ModelRenderDesc g_MagicBlast = {g_NonoshiBlastModel, MODEL_SEMI_TRANS, 0, 128, TPAGE(0, 1, 0, 0), 0};
SVECTOR g_MagicBlastAngles = {0, 0, 0};
ModelRenderDesc g_MagicShards = {g_NonoshiShardsModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
VECTOR g_MagicShardsScale = {0x3000, 0x3000, 0x3000};
SVECTOR g_MagicShardsAngles = {0, 0, 0};
ModelRenderDesc g_MagicLetter = {g_NonoshiShardsModel, MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
s32* g_MagicLetterModels[LETTER_COUNT] = {
    g_NonoshiShardsModel, g_NonoshiLetterModel1, g_NonoshiLetterModel2, g_NonoshiLetterModel3, g_NonoshiLetterModel4,
};
#endif
