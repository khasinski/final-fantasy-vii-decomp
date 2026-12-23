//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect gas, after its pictures and models.
#if defined(RETAIL_JP) == defined(JP_PLACE) // the first release has gas_data_jp.c
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)

extern s32 g_GasFireballModel1[];
extern s32 g_GasFireballModel2[];
extern s32 g_GasFireballModel3[];
extern s32 g_GasFireballModel4[];
extern s32 g_GasFireballModel5[];
extern s32 g_GasFireballModel6[];
extern s32 g_GasFireballModel7[];
extern s32 g_GasFireballModel8[];

static SPRITE_ANIM(1) s_FireballGlowAnim = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_CELL(64, SPRITE_TRANS, 2, 0, PAGE(1, 896, 0), getClut(128, 482)),
    },
};

static SPRITE_ANIM(8) s_ExplosionAnim0 = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_ROW_32(SPRITE_TRANS, 5, PAGE(1, 768, 256), getClut(112, 499)),
    },
};

static SPRITE_ANIM(16) s_ExplosionAnim1 = {
    SPRITE_ANIM_MARK, 16, {
        SPRITE_ROW_64(SPRITE_TRANS, 0, PAGE(1, 960, 0), getClut(128, 484)),
        SPRITE_ROW_64(SPRITE_TRANS, 1, PAGE(1, 960, 0), getClut(128, 484)),
        SPRITE_ROW_64(SPRITE_TRANS, 2, PAGE(1, 960, 0), getClut(128, 484)),
        SPRITE_ROW_64(SPRITE_TRANS, 3, PAGE(1, 960, 0), getClut(128, 484)),
    },
};

static SPRITE_ANIM(8) s_ExplosionAnim2 = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_ROW_64(SPRITE_TRANS, 2, PAGE(1, 896, 0), getClut(128, 485)),
        SPRITE_ROW_64(SPRITE_TRANS, 3, PAGE(1, 896, 0), getClut(128, 485)),
    },
};

static SPRITE_ANIM(20) s_DebrisAnim = {
    SPRITE_ANIM_MARK, 20, {
        SPRITE_CELL(32, SPRITE_TRANS, 0, 0, PAGE(1, 896, 0), getClut(128, 481)),
        SPRITE_CELL(32, SPRITE_TRANS, 1, 0, PAGE(1, 896, 0), getClut(128, 481)),
        SPRITE_CELL(32, SPRITE_TRANS, 2, 0, PAGE(1, 896, 0), getClut(128, 481)),
        SPRITE_CELL(32, SPRITE_TRANS, 3, 0, PAGE(1, 896, 0), getClut(128, 481)),
        SPRITE_CELL(16, SPRITE_TRANS, 0, 2, PAGE(1, 896, 0), getClut(128, 481)),
        SPRITE_CELL(16, SPRITE_TRANS, 1, 2, PAGE(1, 896, 0), getClut(128, 481)),
        SPRITE_CELL(16, SPRITE_TRANS, 2, 2, PAGE(1, 896, 0), getClut(128, 481)),
        SPRITE_CELL(16, SPRITE_TRANS, 3, 2, PAGE(1, 896, 0), getClut(128, 481)),
        SPRITE_CELL(16, SPRITE_TRANS, 4, 2, PAGE(1, 896, 0), getClut(128, 481)),
        SPRITE_CELL(16, SPRITE_TRANS, 5, 2, PAGE(1, 896, 0), getClut(128, 481)),
        SPRITE_CELL(16, SPRITE_TRANS, 6, 2, PAGE(1, 896, 0), getClut(128, 481)),
        SPRITE_CELL(16, SPRITE_TRANS, 7, 2, PAGE(1, 896, 0), getClut(128, 481)),
        SPRITE_CELL(16, SPRITE_TRANS, 0, 3, PAGE(1, 896, 0), getClut(128, 481)),
        SPRITE_CELL(16, SPRITE_TRANS, 1, 3, PAGE(1, 896, 0), getClut(128, 481)),
        SPRITE_CELL(16, SPRITE_TRANS, 2, 3, PAGE(1, 896, 0), getClut(128, 481)),
        SPRITE_CELL(16, SPRITE_TRANS, 3, 3, PAGE(1, 896, 0), getClut(128, 481)),
        SPRITE_CELL(16, SPRITE_TRANS, 4, 3, PAGE(1, 896, 0), getClut(128, 481)),
        SPRITE_CELL(16, SPRITE_TRANS, 5, 3, PAGE(1, 896, 0), getClut(128, 481)),
        SPRITE_CELL(16, SPRITE_TRANS, 6, 3, PAGE(1, 896, 0), getClut(128, 481)),
        SPRITE_CELL(16, SPRITE_TRANS, 7, 3, PAGE(1, 896, 0), getClut(128, 481)),
    },
};

SpriteRenderDesc g_MagicExplosion = {0, {128, 128, 128, SPRITE_POLY}};
SpriteAnim* g_MagicExplosionAnimations[] = {
    (SpriteAnim*)&s_ExplosionAnim0,
    (SpriteAnim*)&s_ExplosionAnim1,
    (SpriteAnim*)&s_ExplosionAnim2,
};
SpriteRenderDesc g_MagicDebris = {(SpriteAnim*)&s_DebrisAnim, {128, 128, 128, SPRITE_POLY}};
SVECTOR g_MagicFireballRotation = {-0x400, 0, 0};
ModelRenderDesc g_MagicFireball = {0, MODEL_SEMI_TRANS | MODEL_NO_CULL, 0, 128, TPAGE(0, 1, 0, 0), 0};
SpriteRenderDesc g_MagicFireballGlow = {(SpriteAnim*)&s_FireballGlowAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
s32* g_MagicFireballModels[] = {
    g_GasFireballModel1, g_GasFireballModel2, g_GasFireballModel3, g_GasFireballModel4, g_GasFireballModel5,
    g_GasFireballModel6, g_GasFireballModel7, g_GasFireballModel8,
};
#endif
