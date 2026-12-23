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
    SPRITE_ANIM_MARK, 6,
    SPRITE_FRAME(SPRITE_TRANS, -8, -8, 184, 136, PAGE(1, 768, 256), getClut(112, 500), 16, 16, 16, 16),
    {
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 0, 128, PAGE(1, 768, 256), getClut(112, 500), 56, 56, 32, 31),
            SPRITE_QUAD(SPRITE_TRANS, 24, -24, 56, 136, PAGE(1, 768, 256), getClut(112, 500), 8, 8, 24, 23),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -32, -1, 56, 136, PAGE(1, 768, 256),
                getClut(112, 500), 8, 8, 24, 23),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -24, -1, 0, 128, PAGE(1, 768, 256),
                getClut(112, 500), 56, 56, 32, 31),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -24, 64, 136, PAGE(1, 768, 256), getClut(112, 500), 64, 64, 24, 23),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -32, -1, 64, 136, PAGE(1, 768, 256),
                getClut(112, 500), 64, 64, 24, 23),
            SPRITE_QUAD(SPRITE_TRANS, -8, -32, 88, 128, PAGE(1, 768, 256), getClut(112, 500), 16, 16, 8, 8),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -8, 23, 88, 128, PAGE(1, 768, 256),
                getClut(112, 500), 16, 16, 8, 8),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 128, 128, PAGE(1, 768, 256), getClut(112, 500), 56, 56, 32, 31),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -24, -1, 128, 128, PAGE(1, 768, 256),
                getClut(112, 500), 56, 56, 32, 31),
            SPRITE_QUAD(SPRITE_TRANS, 24, -8, 184, 152, PAGE(1, 768, 256), getClut(112, 500), 8, 8, 8, 7),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -32, -1, 184, 152, PAGE(1, 768, 256),
                getClut(112, 500), 8, 8, 8, 7),
        }},
    },
    {0, 6, {
        SPRITE_QUAD(SPRITE_TRANS, -24, -32, 200, 128, PAGE(1, 768, 256), getClut(112, 500), 56, 55, 32, 31),
        SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -32, -1, 200, 128, PAGE(1, 768, 256),
            getClut(112, 500), 56, 55, 32, 31),
        SPRITE_QUAD(SPRITE_TRANS, -32, -8, 192, 152, PAGE(1, 768, 256), getClut(112, 500), 8, 8, 8, 7),
        SPRITE_QUAD(SPRITE_TRANS, -32, -32, 192, 128, PAGE(1, 768, 256), getClut(112, 500), 8, 8, 8, 8),
        SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, 24, 23, 192, 128, PAGE(1, 768, 256),
            getClut(112, 500), 8, 8, 8, 8),
        SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, 24, -1, 192, 152, PAGE(1, 768, 256),
            getClut(112, 500), 8, 8, 8, 7),
    }},
    {0, 10, {
        SPRITE_QUAD(SPRITE_TRANS, -32, -32, 56, 128, PAGE(1, 768, 256), getClut(112, 500), 8, 8, 8, 8),
        SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, 24, 23, 56, 128, PAGE(1, 768, 256), getClut(112, 500),
            8, 8, 8, 8),
        SPRITE_QUAD(SPRITE_TRANS, -15, -32, 64, 128, PAGE(1, 768, 256), getClut(112, 500), 16, 16, 8, 8),
        SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -1, 23, 64, 128, PAGE(1, 768, 256), getClut(112, 500),
            16, 16, 8, 8),
        SPRITE_QUAD(SPRITE_TRANS, 16, -24, 80, 128, PAGE(1, 768, 256), getClut(112, 500), 8, 8, 8, 8),
        SPRITE_QUAD(SPRITE_TRANS, -32, -8, 104, 128, PAGE(1, 768, 256), getClut(112, 500), 8, 8, 8, 8),
        SPRITE_QUAD(SPRITE_TRANS, 24, -8, 112, 128, PAGE(1, 768, 256), getClut(112, 500), 8, 8, 8, 8),
        SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -32, -1, 112, 128, PAGE(1, 768, 256),
            getClut(112, 500), 8, 8, 8, 8),
        SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, 24, -1, 104, 128, PAGE(1, 768, 256),
            getClut(112, 500), 8, 8, 8, 8),
        SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -24, 15, 80, 128, PAGE(1, 768, 256),
            getClut(112, 500), 8, 8, 8, 8),
    }},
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
