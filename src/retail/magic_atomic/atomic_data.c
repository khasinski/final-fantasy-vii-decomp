//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect atomic, after its pictures and models.
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)
#define PALETTE(row) getClut(128, 480 + (row))

extern s32 g_AtomicPillarModel[];
extern u_long g_AtomicBallRingModel1[];
extern u_long g_AtomicBallRingModel2[];
extern u_long g_AtomicBallRingModel3[];
extern u_long g_AtomicBallRingModel4[];
extern u_long g_AtomicBallRingModel5[];
extern s32 g_AtomicSkyModel[];

// not used
static SPRITE_ANIM(8) s_UnusedAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_FRAME(SPRITE_TRANS, -16, -128, 0, 0, PAGE(1, 768, 0), PALETTE(0), 32, 32, 128, 128),
        SPRITE_FRAME(SPRITE_TRANS, -16, -128, 32, 0, PAGE(1, 768, 0), PALETTE(0), 32, 32, 128, 128),
        SPRITE_FRAME(SPRITE_TRANS, -16, -128, 64, 0, PAGE(1, 768, 0), PALETTE(0), 32, 32, 128, 128),
        SPRITE_FRAME(SPRITE_TRANS, -16, -128, 96, 0, PAGE(1, 768, 0), PALETTE(0), 32, 32, 128, 128),
        SPRITE_FRAME(SPRITE_TRANS, -16, -128, 128, 0, PAGE(1, 768, 0), PALETTE(0), 32, 32, 128, 128),
        SPRITE_FRAME(SPRITE_TRANS, -16, -128, 160, 0, PAGE(1, 768, 0), PALETTE(0), 32, 32, 128, 128),
        SPRITE_FRAME(SPRITE_TRANS, -16, -128, 192, 0, PAGE(1, 768, 0), PALETTE(0), 32, 32, 128, 128),
        SPRITE_FRAME(SPRITE_TRANS, -16, -128, 224, 0, PAGE(1, 768, 0), PALETTE(0), 32, 31, 128, 128),
    },
};

static SPRITE_ANIM(16) s_SparkAnim0 = {
    SPRITE_ANIM_MARK, 16, {
        SPRITE_FRAME(SPRITE_TRANS, -8, -248, 0, 0, PAGE(1, 960, 0), PALETTE(3), 16, 16, 128, 128),
        SPRITE_FRAME(SPRITE_TRANS, -8, -248, 16, 0, PAGE(1, 960, 0), PALETTE(3), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_TRANS, -8, -248, 32, 0, PAGE(1, 960, 0), PALETTE(3), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_TRANS, -8, -248, 48, 0, PAGE(1, 960, 0), PALETTE(3), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_TRANS, -8, -248, 64, 0, PAGE(1, 960, 0), PALETTE(3), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_TRANS, -8, -248, 80, 0, PAGE(1, 960, 0), PALETTE(3), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_TRANS, -8, -248, 96, 0, PAGE(1, 960, 0), PALETTE(3), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_TRANS, -8, -248, 112, 0, PAGE(1, 960, 0), PALETTE(3), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_TRANS, -8, -248, 128, 0, PAGE(1, 960, 0), PALETTE(3), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_TRANS, -8, -248, 144, 0, PAGE(1, 960, 0), PALETTE(3), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_TRANS, -8, -248, 160, 0, PAGE(1, 960, 0), PALETTE(3), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_TRANS, -8, -248, 176, 0, PAGE(1, 960, 0), PALETTE(3), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_TRANS, -8, -248, 192, 0, PAGE(1, 960, 0), PALETTE(3), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_TRANS, -8, -248, 208, 0, PAGE(1, 960, 0), PALETTE(3), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_TRANS, -8, -248, 224, 0, PAGE(1, 960, 0), PALETTE(3), 16, 16, 136, 136),
        SPRITE_FRAME(SPRITE_TRANS, -8, -248, 224, 136, PAGE(1, 960, 0), PALETTE(3), 16, 16, 112, 112),
    },
};

static SPRITE_ANIM(16) s_SparkAnim1 = {
    SPRITE_ANIM_MARK, 16, {
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS, -8, -248, 0, 0, PAGE(1, 960, 0), PALETTE(3), 16, 16, 128, 128),
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS, -8, -248, 16, 0, PAGE(1, 960, 0), PALETTE(3), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS, -8, -248, 32, 0, PAGE(1, 960, 0), PALETTE(3), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS, -8, -248, 48, 0, PAGE(1, 960, 0), PALETTE(3), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS, -8, -248, 64, 0, PAGE(1, 960, 0), PALETTE(3), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS, -8, -248, 80, 0, PAGE(1, 960, 0), PALETTE(3), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS, -8, -248, 96, 0, PAGE(1, 960, 0), PALETTE(3), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS, -8, -248, 112, 0, PAGE(1, 960, 0), PALETTE(3), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS, -8, -248, 128, 0, PAGE(1, 960, 0), PALETTE(3), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS, -8, -248, 144, 0, PAGE(1, 960, 0), PALETTE(3), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS, -8, -248, 160, 0, PAGE(1, 960, 0), PALETTE(3), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS, -8, -248, 176, 0, PAGE(1, 960, 0), PALETTE(3), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS, -8, -248, 192, 0, PAGE(1, 960, 0), PALETTE(3), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS, -8, -248, 208, 0, PAGE(1, 960, 0), PALETTE(3), 16, 16, 248, 248),
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS, -8, -248, 224, 0, PAGE(1, 960, 0), PALETTE(3), 16, 16, 136, 136),
        SPRITE_FRAME(SPRITE_FLIP_U | SPRITE_TRANS, -8, -248, 224, 136, PAGE(1, 960, 0), PALETTE(3), 16, 16, 112, 112),
    },
};

// not used
static SPRITE_ANIM_OF(1, 4) s_UnusedAnim2 = {
    SPRITE_ANIM_MARK, 1, {
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 240, 128, PAGE(1, 960, 0), PALETTE(9), 16, 15, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -16, -32, 240, 160, PAGE(1, 960, 0), PALETTE(9), 16, 15, 32, 32),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_TRANS, 16, -32, 240, 128, PAGE(1, 960, 0), PALETTE(9), 16, 15, 32, 32),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_TRANS, 0, -32, 240, 160, PAGE(1, 960, 0), PALETTE(9), 16, 15, 32, 32),
        }},
    },
};

static SPRITE_ANIM_OF(1, 8) s_LightAnim0 = {
    SPRITE_ANIM_MARK, 1, {
        {0, 8, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 240, 128, PAGE(1, 960, 0), PALETTE(9), 16, 15, 32, 32),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_TRANS, 16, -32, 240, 128, PAGE(1, 960, 0), PALETTE(9), 16, 15, 32, 32),
            SPRITE_QUAD(SPRITE_FLIP_V | SPRITE_TRANS, -32, 0, 240, 128, PAGE(1, 960, 0), PALETTE(9), 16, 15, 32, 32),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, 16, 0, 240, 128, PAGE(1, 960, 0), PALETTE(9), 16,
                15, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -16, -32, 240, 160, PAGE(1, 960, 0), PALETTE(9), 16, 15, 32, 32),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_TRANS, 0, -32, 240, 160, PAGE(1, 960, 0), PALETTE(9), 16, 15, 32, 32),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, 0, 0, 240, 160, PAGE(1, 960, 0), PALETTE(9), 16,
                15, 32, 32),
            SPRITE_QUAD(SPRITE_FLIP_V | SPRITE_TRANS, -16, 0, 240, 160, PAGE(1, 960, 0), PALETTE(9), 16, 15, 32, 32),
        }},
    },
};

static SPRITE_ANIM_OF(1, 2) s_LightAnim1 = {
    SPRITE_ANIM_MARK, 1, {
        {0, 2, {
            SPRITE_QUAD(SPRITE_TRANS, -16, -16, 240, 192, PAGE(1, 960, 0), PALETTE(10), 16, 15, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -16, 240, 224, PAGE(1, 960, 0), PALETTE(10), 16, 15, 32, 31),
        }},
    },
};

static SPRITE_ANIM(6) s_BoltAnim = {
    SPRITE_ANIM_MARK, 6, {
        SPRITE_FRAME(SPRITE_TRANS, -16, -128, 0, 128, PAGE(1, 768, 0), PALETTE(4), 32, 32, 128, 127),
        SPRITE_FRAME(SPRITE_TRANS, -16, -128, 32, 128, PAGE(1, 768, 0), PALETTE(4), 32, 32, 128, 127),
        SPRITE_FRAME(SPRITE_TRANS, -16, -128, 64, 128, PAGE(1, 768, 0), PALETTE(4), 32, 32, 128, 127),
        SPRITE_FRAME(SPRITE_TRANS, -16, -128, 96, 128, PAGE(1, 768, 0), PALETTE(4), 32, 32, 128, 127),
        SPRITE_FRAME(SPRITE_TRANS, -16, -128, 128, 128, PAGE(1, 768, 0), PALETTE(4), 32, 32, 128, 127),
        SPRITE_FRAME(SPRITE_TRANS, -16, -128, 160, 128, PAGE(1, 768, 0), PALETTE(4), 32, 32, 128, 127),
    },
};

static SPRITE_ANIM_OF(1, 2) s_SparkleAnim = {
    SPRITE_ANIM_MARK, 1, {
        {0, 2, {
            SPRITE_QUAD(SPRITE_TRANS, -16, -16, 240, 64, PAGE(1, 960, 0), PALETTE(8), 16, 15, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -16, 240, 96, PAGE(1, 960, 0), PALETTE(8), 16, 15, 32, 32),
        }},
    },
};

static SPRITE_ANIM(12) s_PuffAnim0 = {
    SPRITE_ANIM_MARK, 12, {
        SPRITE_ROW_64(SPRITE_TRANS, 0, PAGE(1, 832, 0), PALETTE(1)),
        SPRITE_ROW_64(SPRITE_TRANS, 1, PAGE(1, 832, 0), PALETTE(1)),
        SPRITE_ROW_64(SPRITE_TRANS, 2, PAGE(1, 832, 0), PALETTE(1)),
    },
};

static SPRITE_ANIM(12) s_PuffAnim1 = {
    SPRITE_ANIM_MARK, 12, {
        SPRITE_ROW_64(SPRITE_FLIP_U | SPRITE_TRANS, 0, PAGE(1, 832, 0), PALETTE(1)),
        SPRITE_ROW_64(SPRITE_FLIP_U | SPRITE_TRANS, 1, PAGE(1, 832, 0), PALETTE(1)),
        SPRITE_ROW_64(SPRITE_FLIP_U | SPRITE_TRANS, 2, PAGE(1, 832, 0), PALETTE(1)),
    },
};

static SPRITE_ANIM(12) s_PuffAnim2 = {
    SPRITE_ANIM_MARK, 12, {
        SPRITE_ROW_64(SPRITE_FLIP_V | SPRITE_TRANS, 0, PAGE(1, 832, 0), PALETTE(1)),
        SPRITE_ROW_64(SPRITE_FLIP_V | SPRITE_TRANS, 1, PAGE(1, 832, 0), PALETTE(1)),
        SPRITE_ROW_64(SPRITE_FLIP_V | SPRITE_TRANS, 2, PAGE(1, 832, 0), PALETTE(1)),
    },
};

static SPRITE_ANIM(12) s_PuffAnim3 = {
    SPRITE_ANIM_MARK, 12, {
        SPRITE_ROW_64(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, 0, PAGE(1, 832, 0), PALETTE(1)),
        SPRITE_ROW_64(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, 1, PAGE(1, 832, 0), PALETTE(1)),
        SPRITE_ROW_64(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, 2, PAGE(1, 832, 0), PALETTE(1)),
    },
};

static SPRITE_ANIM(16) s_PuffAnim4 = {
    SPRITE_ANIM_MARK, 16, {
        SPRITE_ROW_64(SPRITE_TRANS, 0, PAGE(1, 896, 0), PALETTE(5)),
        SPRITE_ROW_64(SPRITE_TRANS, 1, PAGE(1, 896, 0), PALETTE(5)),
        SPRITE_ROW_64(SPRITE_TRANS, 2, PAGE(1, 896, 0), PALETTE(5)),
        SPRITE_ROW_64(SPRITE_TRANS, 3, PAGE(1, 896, 0), PALETTE(5)),
    },
};

SpriteRenderDesc g_MagicPuff = {0, {128, 128, 128, SPRITE_POLY}};
SpriteAnim* g_MagicPuffFrames[5] = {
    (SpriteAnim*)&s_PuffAnim0,
    (SpriteAnim*)&s_PuffAnim1,
    (SpriteAnim*)&s_PuffAnim2,
    (SpriteAnim*)&s_PuffAnim3,
    (SpriteAnim*)&s_PuffAnim4,
};
SpriteRenderDesc g_MagicBolt = {(SpriteAnim*)&s_BoltAnim, {128, 128, 128, SPRITE_POLY}};
s16 g_MagicBoltOrder[48] = {
    0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 0, 1, 2, 3, 4, 5, 0, 1, 2, 3, 4, 5, 0, 1, 2,
    3, 4, 5, 0, 1, 2, 3, 4, 5,
};
SpriteRenderDesc g_MagicSparkle = {(SpriteAnim*)&s_SparkleAnim, {128, 128, 128, SPRITE_POLY}};
SpriteRenderDesc g_MagicLight = {0, {128, 128, 128, SPRITE_POLY}};
SpriteAnim* g_MagicLightFrames[2] = {(SpriteAnim*)&s_LightAnim0, (SpriteAnim*)&s_LightAnim1};
ModelRenderDesc g_MagicBlast = {0, MODEL_SEMI_TRANS, 0, 0, TPAGE(0, 1, 0, 0), 0};
SpriteRenderDesc g_MagicBlastLight = {(SpriteAnim*)&s_LightAnim1, {128, 128, 128, SPRITE_POLY}};
SpriteRenderDesc g_MagicSpark = {0, {128, 128, 128, SPRITE_POLY}};
SpriteAnim* g_MagicSparkFrames[2] = {(SpriteAnim*)&s_SparkAnim0, (SpriteAnim*)&s_SparkAnim1};
s16 g_MagicSparkOrder[28] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
};
ModelRenderDesc g_MagicPillar = {g_AtomicPillarModel, MODEL_SEMI_TRANS | MODEL_NO_CULL, 0, 128, TPAGE(0, 1, 0, 0), 0};
s16 g_MagicBallLevel = 0;
s16 g_MagicBallStep = 0;
VECTOR g_MagicBallScale = {0x2C00, 0x2C00, 0x2C00};
VECTOR g_MagicBallGlowScale = {0x1200, 0x1200, 0x1200};
ModelRenderDesc g_MagicBallRing = {0, MODEL_SEMI_TRANS, 0, 0, TPAGE(0, 1, 0, 0), 0};
ModelRenderDesc g_MagicBall = {0, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
u_long* g_MagicBallRingModels[5] = {
    g_AtomicBallRingModel1, g_AtomicBallRingModel2, g_AtomicBallRingModel3, g_AtomicBallRingModel4,
    g_AtomicBallRingModel5,
};
s16 g_MagicBallRingOrder[] = {
    0, 1, 1, 1, 2, 2, 2, 3, 3, 3, 4, 4, 4, 1, 1, 2, 2, 3, 3, 4, 4, 1, 1, 2, 2, 3, 3, 4, 4, 1, 2, 3, 4,
};
s16 g_MagicSkyLevel = 0;
ModelRenderDesc g_MagicSky = {g_AtomicSkyModel, MODEL_SEMI_TRANS | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0};
