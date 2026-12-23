//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect koudan1, after its pictures and models.
#if defined(RETAIL_JP) == defined(JP_PLACE) // the first release has koudan1_data_jp.c
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)
#define PALETTE(row) getClut(128, 480 + (row))

extern s32 g_Koudan1HitRingModel[];

SPRITE_ANIM(1) g_MagicShotHead = {
    SPRITE_ANIM_MARK, 1, {
#ifdef RETAIL_JP
        SPRITE_CELL(64, SPRITE_TRANS, 0, 0, PAGE(1, 768, 0), PALETTE(0)),
#else
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 0, 0, PAGE(1, 768, 0), PALETTE(0), 64, 63, 64, 63),
#endif
    },
};

SPRITE_ANIM(1) g_MagicShotHalo = {
    SPRITE_ANIM_MARK, 1, {
#ifdef RETAIL_JP
        SPRITE_CELL(64, SPRITE_TRANS, 0, 0, PAGE(1, 960, 0), PALETTE(13)),
#else
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 0, 0, PAGE(1, 960, 0), PALETTE(13), 64, 63, 64, 63),
#endif
    },
};

SPRITE_ANIM(1) g_MagicShotCore = {
    SPRITE_ANIM_MARK, 1, {
#ifdef RETAIL_JP
        SPRITE_CELL(128, SPRITE_TRANS, 0, 0, PAGE(1, 832, 0), PALETTE(10)),
#else
        SPRITE_FRAME(SPRITE_TRANS, -64, -64, 0, 0, PAGE(1, 832, 0), PALETTE(10), 128, 127, 128, 127),
#endif
    },
};

SPRITE_ANIM_OF(1, 4) g_MagicShotCoreGlow = {
    SPRITE_ANIM_MARK, 1, {
        {0, 4, {
#ifdef RETAIL_JP
            SPRITE_QUAD(SPRITE_TRANS, -112, -112, 136, 8, PAGE(1, 832, 0), PALETTE(12), 112, 112, 112, 112),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_TRANS, 0, -112, 136, 8, PAGE(1, 832, 0), PALETTE(12), 112, 112, 112,
                112),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, 0, 0, 136, 8, PAGE(1, 832, 0), PALETTE(12), 112,
                112, 112, 112),
            SPRITE_QUAD(SPRITE_FLIP_V | SPRITE_TRANS, -112, 0, 136, 8, PAGE(1, 832, 0), PALETTE(12), 112, 112, 112,
                112),
#else
            SPRITE_QUAD(SPRITE_TRANS, -112, -112, 136, 8, PAGE(1, 832, 0), PALETTE(12), 112, 111, 112, 111),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_TRANS, 0, -112, 136, 8, PAGE(1, 832, 0), PALETTE(12), 112, 111, 112,
                111),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, 0, 0, 136, 8, PAGE(1, 832, 0), PALETTE(12), 112,
                111, 112, 111),
            SPRITE_QUAD(SPRITE_FLIP_V | SPRITE_TRANS, -112, 0, 136, 8, PAGE(1, 832, 0), PALETTE(12), 112, 111, 112,
                111),
#endif
        }},
    },
};

SPRITE_ANIM(1) g_MagicShotTail0 = {
    SPRITE_ANIM_MARK, 1, {
#ifdef RETAIL_JP
        SPRITE_CELL(64, SPRITE_TRANS, 1, 0, PAGE(1, 768, 0), PALETTE(1)),
#else
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 64, 0, PAGE(1, 768, 0), PALETTE(1), 64, 63, 64, 63),
#endif
    },
};

SPRITE_ANIM(1) g_MagicShotTail1 = {
    SPRITE_ANIM_MARK, 1, {
#ifdef RETAIL_JP
        SPRITE_CELL(64, SPRITE_TRANS, 2, 0, PAGE(1, 768, 0), PALETTE(2)),
#else
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 128, 0, PAGE(1, 768, 0), PALETTE(2), 64, 63, 64, 63),
#endif
    },
};

SPRITE_ANIM(1) g_MagicShotTail2 = {
    SPRITE_ANIM_MARK, 1, {
#ifdef RETAIL_JP
        SPRITE_CELL(64, SPRITE_TRANS, 3, 0, PAGE(1, 768, 0), PALETTE(3)),
#else
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 192, 0, PAGE(1, 768, 0), PALETTE(3), 64, 63, 64, 63),
#endif
    },
};

SPRITE_ANIM(1) g_MagicShotTail3 = {
    SPRITE_ANIM_MARK, 1, {
#ifdef RETAIL_JP
        SPRITE_CELL(32, SPRITE_TRANS, 0, 2, PAGE(1, 768, 0), PALETTE(4)),
#else
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 0, 64, PAGE(1, 768, 0), PALETTE(4), 32, 31, 32, 31),
#endif
    },
};

SPRITE_ANIM(1) g_MagicShotTail4 = {
    SPRITE_ANIM_MARK, 1, {
#ifdef RETAIL_JP
        SPRITE_CELL(32, SPRITE_TRANS, 1, 2, PAGE(1, 768, 0), PALETTE(5)),
#else
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 32, 64, PAGE(1, 768, 0), PALETTE(5), 32, 31, 32, 31),
#endif
    },
};

SPRITE_ANIM(1) g_MagicShotTail5 = {
    SPRITE_ANIM_MARK, 1, {
#ifdef RETAIL_JP
        SPRITE_CELL(128, SPRITE_TRANS, 0, 1, PAGE(1, 768, 0), PALETTE(6)),
#else
        SPRITE_FRAME(SPRITE_TRANS, -64, -64, 0, 128, PAGE(1, 768, 0), PALETTE(6), 128, 127, 128, 127),
#endif
    },
};

SPRITE_ANIM(1) g_MagicShotTail6 = {
    SPRITE_ANIM_MARK, 1, {
#ifdef RETAIL_JP
        SPRITE_CELL(64, SPRITE_TRANS, 1, 1, PAGE(1, 768, 0), PALETTE(7)),
#else
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 64, 64, PAGE(1, 768, 0), PALETTE(7), 64, 63, 64, 63),
#endif
    },
};

SPRITE_ANIM(1) g_MagicShotTail7 = {
    SPRITE_ANIM_MARK, 1, {
#ifdef RETAIL_JP
        SPRITE_CELL(64, SPRITE_TRANS, 2, 1, PAGE(1, 768, 0), PALETTE(8)),
#else
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 128, 64, PAGE(1, 768, 0), PALETTE(8), 64, 63, 64, 63),
#endif
    },
};

SPRITE_ANIM(1) g_MagicShotTail8 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_CELL(128, SPRITE_TRANS, 1, 1, PAGE(1, 768, 0), PALETTE(9)),
    },
};

SPRITE_ANIM_OF(1, 4) g_MagicShotTail9 = {
    SPRITE_ANIM_MARK, 1, {
        {0, 4, {
#ifdef RETAIL_JP
            SPRITE_QUAD(SPRITE_TRANS, -112, -112, 0, 128, PAGE(1, 832, 0), PALETTE(11), 112, 112, 112, 112),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_TRANS, 0, -112, 0, 128, PAGE(1, 832, 0), PALETTE(11), 112, 112, 112,
                112),
            SPRITE_QUAD(SPRITE_FLIP_V | SPRITE_TRANS, -112, 0, 0, 128, PAGE(1, 832, 0), PALETTE(11), 112, 112, 112,
                112),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, 0, 0, 0, 128, PAGE(1, 832, 0), PALETTE(11), 112,
                112, 112, 112),
#else
            SPRITE_QUAD(SPRITE_TRANS, -112, -112, 0, 128, PAGE(1, 832, 0), PALETTE(11), 112, 111, 112, 111),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_TRANS, 0, -112, 0, 128, PAGE(1, 832, 0), PALETTE(11), 112, 111, 112,
                111),
            SPRITE_QUAD(SPRITE_FLIP_V | SPRITE_TRANS, -112, 0, 0, 128, PAGE(1, 832, 0), PALETTE(11), 112, 111, 112,
                111),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, 0, 0, 0, 128, PAGE(1, 832, 0), PALETTE(11), 112,
                111, 112, 111),
#endif
        }},
    },
};

static SPRITE_ANIM(6) s_SpriteAnim0 = {
    SPRITE_ANIM_MARK, 6, {
        SPRITE_ROW_64(SPRITE_TRANS, 0, PAGE(1, 896, 0), PALETTE(14)),
#ifdef RETAIL_JP
        SPRITE_CELL(64, SPRITE_TRANS, 0, 1, PAGE(1, 896, 0), PALETTE(14)),
        SPRITE_CELL(64, SPRITE_TRANS, 1, 1, PAGE(1, 896, 0), PALETTE(14)),
#else
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 0, 64, PAGE(1, 896, 0), PALETTE(14), 64, 64, 64, 63),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 64, 64, PAGE(1, 896, 0), PALETTE(14), 64, 64, 64, 63),
#endif
    },
};

static SPRITE_ANIM(6) s_SpriteAnim1 = {
    SPRITE_ANIM_MARK, 6, {
        SPRITE_ROW_64(SPRITE_TRANS | SPRITE_PALETTE(1), 0, PAGE(1, 896, 0), PALETTE(15)),
#ifdef RETAIL_JP
        SPRITE_CELL(64, SPRITE_TRANS | SPRITE_PALETTE(1), 0, 1, PAGE(1, 896, 0), PALETTE(15)),
        SPRITE_CELL(64, SPRITE_TRANS | SPRITE_PALETTE(1), 1, 1, PAGE(1, 896, 0), PALETTE(15)),
#else
        SPRITE_FRAME(SPRITE_TRANS | SPRITE_PALETTE(1), -32, -32, 0, 64, PAGE(1, 896, 0), PALETTE(15), 64, 64, 64, 63),
        SPRITE_FRAME(SPRITE_TRANS | SPRITE_PALETTE(1), -32, -32, 64, 64, PAGE(1, 896, 0), PALETTE(15), 64, 64, 64, 63),
#endif
    },
};

static SPRITE_ANIM(6) s_SpriteAnim2 = {
    SPRITE_ANIM_MARK, 6, {
        SPRITE_ROW_64(SPRITE_TRANS | SPRITE_PALETTE(2), 0, PAGE(1, 896, 0), PALETTE(16)),
#ifdef RETAIL_JP
        SPRITE_CELL(64, SPRITE_TRANS | SPRITE_PALETTE(2), 0, 1, PAGE(1, 896, 0), PALETTE(16)),
        SPRITE_CELL(64, SPRITE_TRANS | SPRITE_PALETTE(2), 1, 1, PAGE(1, 896, 0), PALETTE(16)),
#else
        SPRITE_FRAME(SPRITE_TRANS | SPRITE_PALETTE(2), -32, -32, 0, 64, PAGE(1, 896, 0), PALETTE(16), 64, 64, 64, 63),
        SPRITE_FRAME(SPRITE_TRANS | SPRITE_PALETTE(2), -32, -32, 64, 64, PAGE(1, 896, 0), PALETTE(16), 64, 64, 64, 63),
#endif
    },
};

SpriteRenderDesc g_MagicSequence = {0, {128, 128, 128, SPRITE_POLY_TRANS}};
SpriteAnim* g_MagicAnimations[3] = {
    (SpriteAnim*)&s_SpriteAnim0,
    (SpriteAnim*)&s_SpriteAnim1,
    (SpriteAnim*)&s_SpriteAnim2,
};
SpriteRenderDesc g_MagicShot = {0, {128, 128, 128, SPRITE_POLY}};
ModelRenderDesc g_MagicPulseModel = {
    g_Koudan1HitRingModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 128, TPAGE(0, 1, 0, 0), 0,
};
SVECTOR g_MagicPulseRotation = {-0x400, 0, 0};
#endif
