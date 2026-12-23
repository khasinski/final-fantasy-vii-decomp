//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect geki2, after its pictures and models.
#if defined(RETAIL_JP) == defined(JP_PLACE) // the first release has geki2_data_jp.c
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)

extern u_long g_Geki2DomeModel1[];
extern u_long g_Geki2DomeModel2[];
extern u_long g_Geki2DomeModel3[];
extern u_long g_Geki2DomeModel4[];
extern s32 g_Geki2ColumnModel[];
extern s32 g_Geki2RingModel[];
extern u_long g_Geki2CrackModel1[];
extern u_long g_Geki2CrackModel2[];
extern u_long g_Geki2CrackModel3[];
extern u_long g_Geki2CrackModel4[];

static SPRITE_ANIM(6) s_StoneAnim = {
    SPRITE_ANIM_MARK, 6, {
#ifdef RETAIL_JP
        SPRITE_CELL(32, 0, 2, 4, PAGE(1, 768, 0), getClut(128, 482)),
        SPRITE_CELL(32, 0, 3, 4, PAGE(1, 768, 0), getClut(128, 482)),
#else
        SPRITE_FRAME(0, -16, -16, 64, 128, PAGE(1, 768, 0), getClut(128, 482), 32, 31, 32, 32),
        SPRITE_FRAME(0, -16, -16, 96, 128, PAGE(1, 768, 0), getClut(128, 482), 32, 255, 32, 32),
#endif
        SPRITE_CELL(16, 0, 4, 10, PAGE(1, 768, 0), getClut(128, 482)),
#ifdef RETAIL_JP
        SPRITE_CELL(16, 0, 5, 10, PAGE(1, 768, 0), getClut(128, 482)),
        SPRITE_CELL(16, 0, 4, 11, PAGE(1, 768, 0), getClut(128, 482)),
        SPRITE_CELL(16, 0, 5, 11, PAGE(1, 768, 0), getClut(128, 482)),
#else
        SPRITE_FRAME(0, -8, -8, 80, 160, PAGE(1, 768, 0), getClut(128, 482), 16, 15, 16, 16),
        SPRITE_FRAME(0, -8, -8, 64, 176, PAGE(1, 768, 0), getClut(128, 482), 16, 16, 16, 15),
        SPRITE_FRAME(0, -8, -8, 80, 176, PAGE(1, 768, 0), getClut(128, 482), 16, 15, 16, 15),
#endif
    },
};

// g_MagicDustFrameCount is its number of frames.
static SPRITE_ANIM(8) s_DustAnim = {
    SPRITE_ANIM_MARK, 8, {
#ifdef RETAIL_JP
        SPRITE_ROW_32(SPRITE_TRANS | SPRITE_PALETTE(8), 5, PAGE(1, 640, 256), getClut(112, 488)),
#else
        SPRITE_ROW_64(SPRITE_TRANS, 0, PAGE(1, 768, 0), getClut(128, 485)),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 0, 64, PAGE(1, 768, 0), getClut(128, 485), 64, 64, 64, 63),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 64, 64, PAGE(1, 768, 0), getClut(128, 485), 64, 64, 64, 63),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 128, 64, PAGE(1, 768, 0), getClut(128, 485), 64, 64, 64, 63),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 192, 64, PAGE(1, 768, 0), getClut(128, 485), 64, 63, 64, 63),
#endif
    },
};

// g_MagicImpactExactFrameCount is its number of frames.
static SPRITE_ANIM(8) s_ImpactExactAnim = {
    SPRITE_ANIM_MARK, 8, {
#ifdef RETAIL_JP
        SPRITE_FRAME(SPRITE_TRANS, -8, -32, 64, 192, PAGE(1, 768, 0), getClut(128, 485), 16, 16, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -8, -32, 80, 192, PAGE(1, 768, 0), getClut(128, 485), 16, 16, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -8, -32, 96, 192, PAGE(1, 768, 0), getClut(128, 485), 16, 16, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -8, -32, 112, 192, PAGE(1, 768, 0), getClut(128, 485), 16, 16, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -8, -32, 64, 224, PAGE(1, 768, 0), getClut(128, 485), 16, 16, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -8, -32, 80, 224, PAGE(1, 768, 0), getClut(128, 485), 16, 16, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -8, -32, 96, 224, PAGE(1, 768, 0), getClut(128, 485), 16, 16, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -8, -32, 112, 224, PAGE(1, 768, 0), getClut(128, 485), 16, 16, 32, 31),
#else
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 0, 0, PAGE(1, 768, 256), getClut(112, 504), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 32, 0, PAGE(1, 768, 256), getClut(112, 504), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 64, 0, PAGE(1, 768, 256), getClut(112, 504), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 96, 0, PAGE(1, 768, 256), getClut(112, 504), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 128, 0, PAGE(1, 768, 256), getClut(112, 504), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 160, 0, PAGE(1, 768, 256), getClut(112, 504), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 192, 0, PAGE(1, 768, 256), getClut(112, 504), 32, 32, 32, 31),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 224, 0, PAGE(1, 768, 256), getClut(112, 504), 32, 31, 32, 31),
#endif
    },
};

ModelRenderDesc g_MagicDome = {0, 0, 0, 0, TPAGE(0, 1, 0, 0), 0};
u_long* g_MagicDomeModels[4] = {g_Geki2DomeModel1, g_Geki2DomeModel2, g_Geki2DomeModel3, g_Geki2DomeModel4};
SpriteRenderDesc g_MagicDust = {(SpriteAnim*)&s_DustAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
SpriteRenderDesc g_MagicSpark = {(SpriteAnim*)&s_DustAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
SVECTOR g_MagicSparkOffset = {0, 0, 0};
SpriteRenderDesc g_MagicImpactExact = {(SpriteAnim*)&s_ImpactExactAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
SVECTOR g_MagicColumnRotation = {0, 0, 0};
ModelRenderDesc g_MagicColumn = {g_Geki2ColumnModel, MODEL_SEMI_TRANS | MODEL_NO_CULL, 0, 128, TPAGE(0, 1, 0, 0), 0};
VECTOR g_MagicRingScale = {0x2000, 0x2000, 0x2000};
SVECTOR g_MagicRingRotation = {0, 0, 0};
ModelRenderDesc g_MagicRing = {
    g_Geki2RingModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
VECTOR g_MagicCrackScale = {0x2000, 0x2000, 0x2000};
ModelRenderDesc g_MagicCrack = {0, MODEL_SEMI_TRANS | MODEL_NO_CULL, 0, 128, TPAGE(0, 1, 0, 0), 0};
u_long* g_MagicCrackModels[4] = {g_Geki2CrackModel1, g_Geki2CrackModel2, g_Geki2CrackModel3, g_Geki2CrackModel4};
SVECTOR g_MagicCrackRotation = {0, 0, 0};
SpriteRenderDesc g_MagicStone = {(SpriteAnim*)&s_StoneAnim, {128, 128, 128, SPRITE_POLY}};
VECTOR g_MagicShockScale = {0x1000, 0x800, 0x1000};
ModelRenderDesc g_MagicShock = {g_Geki2ColumnModel, MODEL_SEMI_TRANS | MODEL_NO_CULL, 0, 128, TPAGE(0, 1, 0, 0), 64};
SVECTOR g_MagicShockRotation = {0, 0, 0};
s16 g_MagicRingScales[8] = {0x800, 0x900, 0xB00, 0xE00, 0x1000, 0x1800, 0x2000, 0};
s16 g_MagicRingHeights[8] = {-3000, -2400, -1800, -1200, -600, -600, -600, 64};
#endif
