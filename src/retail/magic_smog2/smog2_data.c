//! PSYQ=3.3 CC1=2.6.3
// Animations, descriptors and settings of the effect smog2.
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)
#define PALETTE(row) getClut(128, 480 + (row))

static SPRITE_ANIM(1) s_PuffAnim = {
    SPRITE_ANIM_MARK, 1, {
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 0, 0, PAGE(1, 768, 0), PALETTE(0), 64, 64, 64, 64),
    },
};

// not used
static SPRITE_ANIM(16) s_UnusedAnim = {
    SPRITE_ANIM_MARK, 16, {
        SPRITE_FRAME(SPRITE_TRANS, -64, 0, 0, 0, PAGE(1, 960, 0), PALETTE(4), 128, 128, 8, 8),
        SPRITE_FRAME(SPRITE_TRANS, -64, 0, 0, 8, PAGE(1, 960, 0), PALETTE(4), 128, 128, 8, 8),
        SPRITE_FRAME(SPRITE_TRANS, -64, 0, 0, 16, PAGE(1, 960, 0), PALETTE(4), 128, 128, 8, 8),
        SPRITE_FRAME(SPRITE_TRANS, -64, 0, 0, 24, PAGE(1, 960, 0), PALETTE(4), 128, 128, 8, 8),
        SPRITE_FRAME(SPRITE_TRANS, -64, 0, 0, 32, PAGE(1, 960, 0), PALETTE(4), 128, 128, 8, 8),
        SPRITE_FRAME(SPRITE_TRANS, -64, 0, 0, 40, PAGE(1, 960, 0), PALETTE(4), 128, 128, 8, 8),
        SPRITE_FRAME(SPRITE_TRANS, -64, 0, 0, 48, PAGE(1, 960, 0), PALETTE(4), 128, 128, 8, 8),
        SPRITE_FRAME(SPRITE_TRANS, -64, 0, 0, 56, PAGE(1, 960, 0), PALETTE(4), 128, 128, 8, 8),
        SPRITE_FRAME(SPRITE_TRANS, -64, 0, 0, 64, PAGE(1, 960, 0), PALETTE(4), 128, 128, 8, 8),
        SPRITE_FRAME(SPRITE_TRANS, -64, 0, 0, 72, PAGE(1, 960, 0), PALETTE(4), 128, 128, 8, 8),
        SPRITE_FRAME(SPRITE_TRANS, -64, 0, 0, 80, PAGE(1, 960, 0), PALETTE(4), 128, 128, 8, 8),
        SPRITE_FRAME(SPRITE_TRANS, -64, 0, 0, 88, PAGE(1, 960, 0), PALETTE(4), 128, 128, 8, 8),
        SPRITE_FRAME(SPRITE_TRANS, -64, 0, 0, 96, PAGE(1, 960, 0), PALETTE(4), 128, 128, 8, 8),
        SPRITE_FRAME(SPRITE_TRANS, -64, 0, 0, 104, PAGE(1, 960, 0), PALETTE(4), 128, 128, 8, 8),
        SPRITE_FRAME(SPRITE_TRANS, -64, 0, 0, 112, PAGE(1, 960, 0), PALETTE(4), 128, 128, 8, 8),
        SPRITE_FRAME(SPRITE_TRANS, -64, 0, 0, 120, PAGE(1, 960, 0), PALETTE(4), 128, 128, 8, 8),
    },
};

static SPRITE_ANIM(16) s_SmokeAnim0 = {
    SPRITE_ANIM_MARK, 16, {
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 0, 0, PAGE(1, 896, 0), PALETTE(2), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 64, 0, PAGE(1, 896, 0), PALETTE(2), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 128, 0, PAGE(1, 896, 0), PALETTE(2), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 192, 0, PAGE(1, 896, 0), PALETTE(2), 64, 63, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 0, 64, PAGE(1, 896, 0), PALETTE(2), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 64, 64, PAGE(1, 896, 0), PALETTE(2), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 128, 64, PAGE(1, 896, 0), PALETTE(2), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 192, 64, PAGE(1, 896, 0), PALETTE(2), 64, 63, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 0, 128, PAGE(1, 896, 0), PALETTE(2), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 64, 128, PAGE(1, 896, 0), PALETTE(2), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 128, 128, PAGE(1, 896, 0), PALETTE(2), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 192, 128, PAGE(1, 896, 0), PALETTE(2), 64, 63, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 0, 192, PAGE(1, 896, 0), PALETTE(2), 64, 64, 64, 63),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 64, 192, PAGE(1, 896, 0), PALETTE(2), 64, 64, 64, 63),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 128, 192, PAGE(1, 896, 0), PALETTE(2), 64, 64, 64, 63),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 192, 192, PAGE(1, 896, 0), PALETTE(2), 64, 63, 64, 63),
    },
};

static struct {
    s32 mark;
    s32 frameCount;
    SPRITE_FRAME_OF(2) frame0to1[2];
    SPRITE_FRAME_OF(6) frame2to3[2];
    SPRITE_FRAME_OF(1) frame4;
} s_SmokeAnim1 = {
    SPRITE_ANIM_MARK, 5,
    {
        {0, 2, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 0, 224, PAGE(1, 960, 0), PALETTE(3), 64, 64, 32, 31),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -32, 0, 0, 224, PAGE(1, 960, 0), PALETTE(3), 64,
                64, 32, 31),
        }},
        {0, 2, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 64, 224, PAGE(1, 960, 0), PALETTE(3), 64, 64, 32, 31),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -32, 0, 64, 224, PAGE(1, 960, 0), PALETTE(3), 64,
                64, 32, 31),
        }},
    },
    {
        {0, 6, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 128, 224, PAGE(1, 960, 0), PALETTE(3), 56, 56, 32, 31),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -24, 0, 128, 224, PAGE(1, 960, 0), PALETTE(3), 56,
                56, 32, 31),
            SPRITE_QUAD(SPRITE_TRANS, 24, -32, 184, 224, PAGE(1, 960, 0), PALETTE(3), 8, 8, 8, 8),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -32, 24, 184, 224, PAGE(1, 960, 0), PALETTE(3), 8,
                8, 8, 8),
            SPRITE_QUAD(SPRITE_TRANS, 24, -8, 184, 248, PAGE(1, 960, 0), PALETTE(3), 8, 8, 8, 7),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -32, 0, 184, 248, PAGE(1, 960, 0), PALETTE(3), 8,
                8, 8, 7),
        }},
        {0, 6, {
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -32, 0, 208, 224, PAGE(1, 960, 0), PALETTE(3), 48,
                47, 32, 31),
            SPRITE_QUAD(SPRITE_TRANS, -16, -32, 208, 224, PAGE(1, 960, 0), PALETTE(3), 48, 47, 32, 31),
            SPRITE_QUAD(SPRITE_TRANS, -32, -8, 192, 248, PAGE(1, 960, 0), PALETTE(3), 16, 16, 8, 7),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, 16, 0, 192, 248, PAGE(1, 960, 0), PALETTE(3), 16,
                16, 8, 7),
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 192, 224, PAGE(1, 960, 0), PALETTE(3), 16, 16, 8, 8),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, 16, 24, 192, 224, PAGE(1, 960, 0), PALETTE(3), 16,
                16, 8, 8),
        }},
    },
    SPRITE_FRAME(SPRITE_TRANS, -8, -8, 184, 232, PAGE(1, 960, 0), PALETTE(3), 16, 16, 16, 16),
};

static SPRITE_ANIM(12) s_SmokeAnim2 = {
#include "../magic/anim_sprite_12.h"
};

static SPRITE_ANIM(12) s_SmokeAnim3 = {
#include "../magic/anim_smoke_12.h"
};

static SPRITE_ANIM(12) s_SmokeAnim4 = {
#include "../magic/anim_smoke_12_2.h"
};

static SPRITE_ANIM(12) s_SmokeAnim5 = {
#include "../magic/anim_smoke_12_3.h"
};

static SPRITE_ANIM(8) s_SmokeAnim6 = {
#include "../magic/anim_sprite_8.h"
};

SpriteRenderDesc g_MagicSmoke = {0, {128, 128, 128, SPRITE_POLY}};
s16 g_MagicSmokeSizes[7] = {0x1000, 0x2000, 0x2000, 0x2000, 0x2000, 0x2000, 0x2000};
SpriteAnim* g_MagicSmokeFrames[7] = {
    (SpriteAnim*)&s_SmokeAnim0,
    (SpriteAnim*)&s_SmokeAnim1,
    (SpriteAnim*)&s_SmokeAnim2,
    (SpriteAnim*)&s_SmokeAnim3,
    (SpriteAnim*)&s_SmokeAnim4,
    (SpriteAnim*)&s_SmokeAnim5,
    (SpriteAnim*)&s_SmokeAnim6,
};
SpriteRenderDesc g_MagicPuff = {(SpriteAnim*)&s_PuffAnim, {96, 96, 96, SPRITE_POLY}};
s16 g_MagicPuffSizes[6] = {0x1000, 0x1800, 0x1400, 0x1100, 2432, 0x600};
