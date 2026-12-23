//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect jammer2, after its pictures and models.
#if defined(RETAIL_JP) == defined(JP_PLACE) // the first release has jammer2_data_jp.c
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)
#define PALETTE(row) getClut(128, 480 + (row))

extern s32 g_Jammer2PulseModel[];
extern s32 g_Jammer2RingModel[];

static SPRITE_ANIM(1) s_ChipAnim0 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -32, -64, 0, 0, PAGE(1, 768, 0), PALETTE(0), 64, 64, 128, 128),
    },
};

static SPRITE_ANIM(1) s_ChipAnim1 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -16, -24, 64, 0, PAGE(1, 768, 0), PALETTE(1), 32, 32, 48, 48),
    },
};

static SPRITE_ANIM(1) s_ChipAnim2 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -56, -32, 0, 128, PAGE(1, 768, 0), PALETTE(2), 112, 112, 64, 64),
    },
};

static SPRITE_ANIM(1) s_ChipAnim3 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -40, -16, 96, 8, PAGE(1, 768, 0), PALETTE(3), 80, 80, 32, 32),
    },
};

static SPRITE_ANIM(1) s_ChipAnim4 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -16, -32, 176, 0, PAGE(1, 768, 0), PALETTE(4), 32, 32, 64, 64),
    },
};

static SPRITE_ANIM(1) s_ChipAnim5 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -24, -40, 64, 48, PAGE(1, 768, 0), PALETTE(5), 48, 48, 80, 80),
    },
};

static SPRITE_ANIM(1) s_ChipAnim6 = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(0, -16, -24, 208, 8, PAGE(1, 768, 0), PALETTE(6), 32, 32, 48, 48),
    },
};

static SPRITE_ANIM(6) s_PuffAnim0 = {
    SPRITE_ANIM_MARK, 6, {
        SPRITE_ROW_64(0, 0, PAGE(1, 832, 0), PALETTE(14)),
        SPRITE_CELL(64, 0, 0, 1, PAGE(1, 832, 0), PALETTE(14)),
        SPRITE_CELL(64, 0, 1, 1, PAGE(1, 832, 0), PALETTE(14)),
    },
};

static SPRITE_ANIM(6) s_PuffAnim1 = {
    SPRITE_ANIM_MARK, 6, {
        SPRITE_ROW_64(SPRITE_PALETTE(1), 0, PAGE(1, 832, 0), PALETTE(15)),
        SPRITE_CELL(64, SPRITE_PALETTE(1), 0, 1, PAGE(1, 832, 0), PALETTE(15)),
        SPRITE_CELL(64, SPRITE_PALETTE(1), 1, 1, PAGE(1, 832, 0), PALETTE(15)),
    },
};

static SPRITE_ANIM(6) s_PuffAnim2 = {
    SPRITE_ANIM_MARK, 6, {
        SPRITE_ROW_64(SPRITE_PALETTE(2), 0, PAGE(1, 832, 0), PALETTE(16)),
        SPRITE_CELL(64, SPRITE_PALETTE(2), 0, 1, PAGE(1, 832, 0), PALETTE(16)),
        SPRITE_CELL(64, SPRITE_PALETTE(2), 1, 1, PAGE(1, 832, 0), PALETTE(16)),
    },
};

static SPRITE_ANIM(16) s_PuffAnim3 = {
    SPRITE_ANIM_MARK, 16, {
        SPRITE_ROW_64(0, 0, PAGE(1, 960, 0), PALETTE(7)),
        SPRITE_ROW_64(0, 1, PAGE(1, 960, 0), PALETTE(7)),
        SPRITE_ROW_64(0, 2, PAGE(1, 960, 0), PALETTE(7)),
        SPRITE_ROW_64(0, 3, PAGE(1, 960, 0), PALETTE(7)),
    },
};

static SPRITE_ANIM(16) s_PuffAnim4 = {
    SPRITE_ANIM_MARK, 16, {
        SPRITE_ROW_64(SPRITE_PALETTE(1), 0, PAGE(1, 960, 0), PALETTE(8)),
        SPRITE_ROW_64(SPRITE_PALETTE(1), 1, PAGE(1, 960, 0), PALETTE(8)),
        SPRITE_ROW_64(SPRITE_PALETTE(1), 2, PAGE(1, 960, 0), PALETTE(8)),
        SPRITE_ROW_64(SPRITE_PALETTE(1), 3, PAGE(1, 960, 0), PALETTE(8)),
    },
};

static SPRITE_ANIM(16) s_PuffAnim5 = {
    SPRITE_ANIM_MARK, 16, {
        SPRITE_ROW_64(SPRITE_PALETTE(2), 0, PAGE(1, 960, 0), PALETTE(9)),
        SPRITE_ROW_64(SPRITE_PALETTE(2), 1, PAGE(1, 960, 0), PALETTE(9)),
        SPRITE_ROW_64(SPRITE_PALETTE(2), 2, PAGE(1, 960, 0), PALETTE(9)),
        SPRITE_ROW_64(SPRITE_PALETTE(2), 3, PAGE(1, 960, 0), PALETTE(9)),
    },
};

static SPRITE_ANIM(16) s_PuffAnim6 = {
    SPRITE_ANIM_MARK, 16, {
        SPRITE_ROW_64(SPRITE_PALETTE(3), 0, PAGE(1, 960, 0), PALETTE(10)),
        SPRITE_ROW_64(SPRITE_PALETTE(3), 1, PAGE(1, 960, 0), PALETTE(10)),
        SPRITE_ROW_64(SPRITE_PALETTE(3), 2, PAGE(1, 960, 0), PALETTE(10)),
        SPRITE_ROW_64(SPRITE_PALETTE(3), 3, PAGE(1, 960, 0), PALETTE(10)),
    },
};

static SPRITE_ANIM(16) s_PuffAnim7 = {
    SPRITE_ANIM_MARK, 16, {
        SPRITE_ROW_64(SPRITE_PALETTE(4), 0, PAGE(1, 960, 0), PALETTE(11)),
        SPRITE_ROW_64(SPRITE_PALETTE(4), 1, PAGE(1, 960, 0), PALETTE(11)),
        SPRITE_ROW_64(SPRITE_PALETTE(4), 2, PAGE(1, 960, 0), PALETTE(11)),
        SPRITE_ROW_64(SPRITE_PALETTE(4), 3, PAGE(1, 960, 0), PALETTE(11)),
    },
};

static SPRITE_ANIM(16) s_PuffAnim8 = {
    SPRITE_ANIM_MARK, 16, {
        SPRITE_ROW_64(SPRITE_PALETTE(5), 0, PAGE(1, 960, 0), PALETTE(12)),
        SPRITE_ROW_64(SPRITE_PALETTE(5), 1, PAGE(1, 960, 0), PALETTE(12)),
        SPRITE_ROW_64(SPRITE_PALETTE(5), 2, PAGE(1, 960, 0), PALETTE(12)),
        SPRITE_ROW_64(SPRITE_PALETTE(5), 3, PAGE(1, 960, 0), PALETTE(12)),
    },
};

static SPRITE_ANIM(16) s_PuffAnim9 = {
    SPRITE_ANIM_MARK, 16, {
        SPRITE_ROW_64(SPRITE_PALETTE(6), 0, PAGE(1, 960, 0), PALETTE(13)),
        SPRITE_ROW_64(SPRITE_PALETTE(6), 1, PAGE(1, 960, 0), PALETTE(13)),
        SPRITE_ROW_64(SPRITE_PALETTE(6), 2, PAGE(1, 960, 0), PALETTE(13)),
        SPRITE_ROW_64(SPRITE_PALETTE(6), 3, PAGE(1, 960, 0), PALETTE(13)),
    },
};

SpriteRenderDesc g_MagicPuff = {0, {128, 128, 128, SPRITE_POLY_TRANS}};
// The code uses the first 3.
SpriteAnim* g_MagicPuffAnims[10] = {
    (SpriteAnim*)&s_PuffAnim0,
    (SpriteAnim*)&s_PuffAnim1,
    (SpriteAnim*)&s_PuffAnim2,
    (SpriteAnim*)&s_PuffAnim3,
    (SpriteAnim*)&s_PuffAnim4,
    (SpriteAnim*)&s_PuffAnim5,
    (SpriteAnim*)&s_PuffAnim6,
    (SpriteAnim*)&s_PuffAnim7,
    (SpriteAnim*)&s_PuffAnim8,
    (SpriteAnim*)&s_PuffAnim9,
};
ModelRenderDesc g_MagicPulseModel = {
    g_Jammer2PulseModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 128, TPAGE(0, 1, 0, 0), 0,
};
SVECTOR g_MagicPulseRotation = {-0x400, 0, 0};
s16 g_MagicRingLevel = 0;
VECTOR g_MagicRingScale = {0x1800, 0x1800, 0x1800};
ModelRenderDesc g_MagicRing = {
    g_Jammer2RingModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
SpriteRenderDesc g_MagicChip = {0, {128, 128, 128, SPRITE_POLY_TRANS}};
SpriteAnim* g_MagicChipFrames[7] = {
    (SpriteAnim*)&s_ChipAnim0,
    (SpriteAnim*)&s_ChipAnim1,
    (SpriteAnim*)&s_ChipAnim2,
    (SpriteAnim*)&s_ChipAnim3,
    (SpriteAnim*)&s_ChipAnim4,
    (SpriteAnim*)&s_ChipAnim5,
    (SpriteAnim*)&s_ChipAnim6,
};
#endif
