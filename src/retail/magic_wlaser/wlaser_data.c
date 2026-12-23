//! PSYQ=3.3 CC1=2.6.3
// Animations, descriptors and settings of the effect wlaser.
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)

// g_MagicBeamFrameCount is its number of frames.
static SPRITE_ANIM(8) s_BeamAnim = {
    SPRITE_ANIM_MARK, 8, {
        SPRITE_FRAME(SPRITE_TRANS, 0, -16, 8, 0, PAGE(1, 896, 0), getClut(128, 480), 64, 64, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, 0, -16, 8, 32, PAGE(1, 896, 0), getClut(128, 480), 64, 64, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, 0, -16, 8, 64, PAGE(1, 896, 0), getClut(128, 480), 200, 200, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, 0, -16, 8, 96, PAGE(1, 896, 0), getClut(128, 480), 248, 247, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, 0, -16, 8, 128, PAGE(1, 896, 0), getClut(128, 480), 248, 247, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, 72, -16, 80, 160, PAGE(1, 896, 0), getClut(128, 480), 176, 175, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, 72, -16, 80, 192, PAGE(1, 896, 0), getClut(128, 480), 176, 175, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, 72, -16, 80, 224, PAGE(1, 896, 0), getClut(128, 480), 176, 175, 32, 31),
    },
};

static SPRITE_ANIM(3) s_SpriteAnim0 = {
    SPRITE_ANIM_MARK, 3, {
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 0, 0, PAGE(1, 832, 0), getClut(128, 481), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 32, 0, PAGE(1, 832, 0), getClut(128, 481), 32, 32, 32, 32),
        SPRITE_FRAME(SPRITE_TRANS, -16, -16, 64, 0, PAGE(1, 832, 0), getClut(128, 481), 32, 32, 32, 32),
    },
};

static struct {
    s32 mark;
    s32 frameCount;
    SPRITE_FRAME_OF(1) frame0;
    SPRITE_FRAME_OF(4) frame1to3[3];
    SPRITE_FRAME_OF(6) frame4;
    SPRITE_FRAME_OF(10) frame5;
} s_SpriteAnim1 = {
    SPRITE_ANIM_MARK, 6,
    SPRITE_FRAME(SPRITE_TRANS, -8, -8, 184, 136, PAGE(1, 768, 256), getClut(112, 500), 16, 16, 16, 16),
    {
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 0, 128, PAGE(1, 768, 256), getClut(112, 500), 56, 56, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 24, -24, 56, 136, PAGE(1, 768, 256), getClut(112, 500), 8, 8, 24, 24),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -32, -1, 56, 136, PAGE(1, 768, 256), getClut(112,
                500), 8, 8, 24, 24),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -24, -1, 0, 128, PAGE(1, 768, 256), getClut(112,
                500), 56, 56, 32, 32),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -24, 64, 136, PAGE(1, 768, 256), getClut(112, 500), 64, 64, 24, 24),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -32, -1, 64, 136, PAGE(1, 768, 256), getClut(112,
                500), 64, 64, 24, 24),
            SPRITE_QUAD(SPRITE_TRANS, -8, -32, 88, 128, PAGE(1, 768, 256), getClut(112, 500), 16, 16, 8, 8),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -8, 23, 88, 128, PAGE(1, 768, 256), getClut(112,
                500), 16, 16, 8, 8),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 128, 128, PAGE(1, 768, 256), getClut(112, 500), 56, 56, 32, 32),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -24, -1, 128, 128, PAGE(1, 768, 256), getClut(112,
                500), 56, 56, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 24, -8, 184, 152, PAGE(1, 768, 256), getClut(112, 500), 8, 8, 8, 8),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -32, -1, 184, 152, PAGE(1, 768, 256), getClut(112,
                500), 8, 8, 8, 8),
        }},
    },
    {0, 6, {
        SPRITE_QUAD(SPRITE_TRANS, -24, -32, 200, 128, PAGE(1, 768, 256), getClut(112, 500), 56, 55, 32, 32),
        SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -32, -1, 200, 128, PAGE(1, 768, 256), getClut(112,
            500), 56, 55, 32, 32),
        SPRITE_QUAD(SPRITE_TRANS, -32, -8, 192, 152, PAGE(1, 768, 256), getClut(112, 500), 8, 8, 8, 8),
        SPRITE_QUAD(SPRITE_TRANS, -32, -32, 192, 128, PAGE(1, 768, 256), getClut(112, 500), 8, 8, 8, 8),
        SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, 24, 23, 192, 128, PAGE(1, 768, 256), getClut(112,
            500), 8, 8, 8, 8),
        SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, 24, -1, 192, 152, PAGE(1, 768, 256), getClut(112,
            500), 8, 8, 8, 8),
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
        SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -32, -1, 112, 128, PAGE(1, 768, 256), getClut(112,
            500), 8, 8, 8, 8),
        SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, 24, -1, 104, 128, PAGE(1, 768, 256), getClut(112,
            500), 8, 8, 8, 8),
        SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -24, 15, 80, 128, PAGE(1, 768, 256), getClut(112,
            500), 8, 8, 8, 8),
    }},
};

static SPRITE_ANIM(16) s_SpriteAnim2 = {
    SPRITE_ANIM_MARK, 16, {
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 0, 0, PAGE(1, 768, 0), getClut(128, 482), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 64, 0, PAGE(1, 768, 0), getClut(128, 482), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 128, 0, PAGE(1, 768, 0), getClut(128, 482), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 192, 0, PAGE(1, 768, 0), getClut(128, 482), 64, 63, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 0, 64, PAGE(1, 768, 0), getClut(128, 482), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 64, 64, PAGE(1, 768, 0), getClut(128, 482), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 128, 64, PAGE(1, 768, 0), getClut(128, 482), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 192, 64, PAGE(1, 768, 0), getClut(128, 482), 64, 63, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 0, 128, PAGE(1, 768, 0), getClut(128, 482), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 64, 128, PAGE(1, 768, 0), getClut(128, 482), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 128, 128, PAGE(1, 768, 0), getClut(128, 482), 64, 64, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 192, 128, PAGE(1, 768, 0), getClut(128, 482), 64, 63, 64, 64),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 0, 192, PAGE(1, 768, 0), getClut(128, 482), 64, 64, 64, 63),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 64, 192, PAGE(1, 768, 0), getClut(128, 482), 64, 64, 64, 63),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 128, 192, PAGE(1, 768, 0), getClut(128, 482), 64, 64, 64, 63),
        SPRITE_FRAME(SPRITE_TRANS, -32, -32, 192, 192, PAGE(1, 768, 0), getClut(128, 482), 64, 63, 64, 63),
    },
};

SpriteRenderDesc g_MagicSequence = {0, {128, 128, 128, SPRITE_POLY}};
SpriteAnim* g_MagicAnimations[3] = {
    (SpriteAnim*)&s_SpriteAnim0,
    (SpriteAnim*)&s_SpriteAnim1,
    (SpriteAnim*)&s_SpriteAnim2,
};
SpriteRenderDesc g_MagicBeam = {(SpriteAnim*)&s_BeamAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
SVECTOR g_MagicBeamRotation = {0, -0x400, 0};
