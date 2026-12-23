//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect kaen2, after its pictures and models.
#if defined(RETAIL_JP) == defined(JP_PLACE) // the first release has kaen2_data_jp.c
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)
#define PALETTE(row) getClut(128, 481 + (row))

extern s32 g_Kaen2BallModel1[];
extern s32 g_Kaen2BallModel2[];
extern s32 g_Kaen2BallModel3[];
extern s32 g_Kaen2BallModel4[];
extern s32 g_Kaen2BallModel5[];
extern s32 g_Kaen2BallModel6[];
extern s32 g_Kaen2BallModel7[];
extern s32 g_Kaen2BallModel8[];

static SPRITE_ANIM(8) s_BlastAnim2 = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_ROW_64(SPRITE_TRANS, 2, PAGE(1, 896, 0), PALETTE(4)),
        SPRITE_ROW_64(SPRITE_TRANS, 3, PAGE(1, 896, 0), PALETTE(4)),
    },
};

static SPRITE_ANIM(1) s_GlowAnim = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_CELL(64, SPRITE_TRANS, 2, 0, PAGE(1, 896, 0), PALETTE(1)),
    },
};

static SPRITE_ANIM(8) s_BlastAnim0 = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_ROW_32(SPRITE_TRANS, 2, PAGE(1, 896, 0), PALETTE(2)),
    },
};

static SPRITE_ANIM(16) s_BlastAnim1 = {
    SPRITE_ANIM_MARK, 16, {
        SPRITE_ROW_64(SPRITE_TRANS, 0, PAGE(1, 960, 0), PALETTE(3)),
        SPRITE_ROW_64(SPRITE_TRANS, 1, PAGE(1, 960, 0), PALETTE(3)),
        SPRITE_ROW_64(SPRITE_TRANS, 2, PAGE(1, 960, 0), PALETTE(3)),
        SPRITE_ROW_64(SPRITE_TRANS, 3, PAGE(1, 960, 0), PALETTE(3)),
    },
};

static SPRITE_ANIM(20) s_DebrisAnim = {
    SPRITE_ANIM_MARK, 20, {
        SPRITE_CELL(32, SPRITE_TRANS, 0, 0, PAGE(1, 896, 0), PALETTE(0)),
        SPRITE_CELL(32, SPRITE_TRANS, 1, 0, PAGE(1, 896, 0), PALETTE(0)),
        SPRITE_CELL(32, SPRITE_TRANS, 2, 0, PAGE(1, 896, 0), PALETTE(0)),
        SPRITE_CELL(32, SPRITE_TRANS, 3, 0, PAGE(1, 896, 0), PALETTE(0)),
        SPRITE_CELL(16, SPRITE_TRANS, 0, 2, PAGE(1, 896, 0), PALETTE(0)),
        SPRITE_CELL(16, SPRITE_TRANS, 1, 2, PAGE(1, 896, 0), PALETTE(0)),
        SPRITE_CELL(16, SPRITE_TRANS, 2, 2, PAGE(1, 896, 0), PALETTE(0)),
        SPRITE_CELL(16, SPRITE_TRANS, 3, 2, PAGE(1, 896, 0), PALETTE(0)),
        SPRITE_CELL(16, SPRITE_TRANS, 4, 2, PAGE(1, 896, 0), PALETTE(0)),
        SPRITE_CELL(16, SPRITE_TRANS, 5, 2, PAGE(1, 896, 0), PALETTE(0)),
        SPRITE_CELL(16, SPRITE_TRANS, 6, 2, PAGE(1, 896, 0), PALETTE(0)),
        SPRITE_CELL(16, SPRITE_TRANS, 7, 2, PAGE(1, 896, 0), PALETTE(0)),
        SPRITE_CELL(16, SPRITE_TRANS, 0, 3, PAGE(1, 896, 0), PALETTE(0)),
        SPRITE_CELL(16, SPRITE_TRANS, 1, 3, PAGE(1, 896, 0), PALETTE(0)),
        SPRITE_CELL(16, SPRITE_TRANS, 2, 3, PAGE(1, 896, 0), PALETTE(0)),
        SPRITE_CELL(16, SPRITE_TRANS, 3, 3, PAGE(1, 896, 0), PALETTE(0)),
        SPRITE_CELL(16, SPRITE_TRANS, 4, 3, PAGE(1, 896, 0), PALETTE(0)),
        SPRITE_CELL(16, SPRITE_TRANS, 5, 3, PAGE(1, 896, 0), PALETTE(0)),
        SPRITE_CELL(16, SPRITE_TRANS, 6, 3, PAGE(1, 896, 0), PALETTE(0)),
        SPRITE_CELL(16, SPRITE_TRANS, 7, 3, PAGE(1, 896, 0), PALETTE(0)),
    },
};

SpriteRenderDesc g_MagicBlast = {0, {128, 128, 128, SPRITE_POLY}};
SpriteAnim* g_MagicBlastFrames[3] = {
    (SpriteAnim*)&s_BlastAnim0,
    (SpriteAnim*)&s_BlastAnim1,
    (SpriteAnim*)&s_BlastAnim2,
};
SpriteRenderDesc g_MagicDebris = {(SpriteAnim*)&s_DebrisAnim, {128, 128, 128, SPRITE_POLY}};
SVECTOR g_MagicBallRotation = {-0x400, 0, 0};
VECTOR g_MagicBallScale = {0x800, 0xC00, 0x800};
ModelRenderDesc g_MagicBall = {0, MODEL_SEMI_TRANS | MODEL_NO_CULL, 0, 128, TPAGE(0, 1, 0, 0), 0};
SpriteRenderDesc g_MagicGlow = {(SpriteAnim*)&s_GlowAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
s32* g_MagicBallModels[8] = {
    g_Kaen2BallModel1, g_Kaen2BallModel2, g_Kaen2BallModel3, g_Kaen2BallModel4, g_Kaen2BallModel5, g_Kaen2BallModel6,
    g_Kaen2BallModel7, g_Kaen2BallModel8,
};
#endif
