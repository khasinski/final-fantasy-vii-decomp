//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect onpa, after its pictures and models.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 768, 256)
#define PALETTE(row) getClut(112, 500 + (row))

extern s32 g_OnpaRingModel[];

struct {
    s32 mark;
    s32 frameCount;
    SPRITE_FRAME_OF(1) frame0;
    SPRITE_FRAME_OF(4) frame1to3[3];
    SPRITE_FRAME_OF(6) frame4;
    SPRITE_FRAME_OF(10) frame5;
} g_MagicStarFrames = {
    SPRITE_ANIM_MARK, 6,
    SPRITE_FRAME(SPRITE_TRANS, -8, -8, 184, 136, PAGE, PALETTE(0), 16, 16, 16, 16),
    {
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 0, 128, PAGE, PALETTE(0), 56, 56, 32, 31),
            SPRITE_QUAD(SPRITE_TRANS, 24, -24, 56, 136, PAGE, PALETTE(0), 8, 8, 24, 23),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -32, -1, 56, 136, PAGE, PALETTE(0), 8, 8, 24, 23),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -24, -1, 0, 128, PAGE, PALETTE(0), 56, 56, 32,
                31),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -24, 64, 136, PAGE, PALETTE(0), 64, 64, 24, 23),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -32, -1, 64, 136, PAGE, PALETTE(0), 64, 64, 24,
                23),
            SPRITE_QUAD(SPRITE_TRANS, -8, -32, 88, 128, PAGE, PALETTE(0), 16, 16, 8, 8),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -8, 23, 88, 128, PAGE, PALETTE(0), 16, 16, 8, 8),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 128, 128, PAGE, PALETTE(0), 56, 56, 32, 31),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -24, -1, 128, 128, PAGE, PALETTE(0), 56, 56, 32,
                31),
            SPRITE_QUAD(SPRITE_TRANS, 24, -8, 184, 152, PAGE, PALETTE(0), 8, 8, 8, 7),
            SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -32, -1, 184, 152, PAGE, PALETTE(0), 8, 8, 8, 7),
        }},
    },
    {0, 6, {
        SPRITE_QUAD(SPRITE_TRANS, -24, -32, 200, 128, PAGE, PALETTE(0), 56, 55, 32, 31),
        SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -32, -1, 200, 128, PAGE, PALETTE(0), 56, 55, 32, 31),
        SPRITE_QUAD(SPRITE_TRANS, -32, -8, 192, 152, PAGE, PALETTE(0), 8, 8, 8, 7),
        SPRITE_QUAD(SPRITE_TRANS, -32, -32, 192, 128, PAGE, PALETTE(0), 8, 8, 8, 8),
        SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, 24, 23, 192, 128, PAGE, PALETTE(0), 8, 8, 8, 8),
        SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, 24, -1, 192, 152, PAGE, PALETTE(0), 8, 8, 8, 7),
    }},
    {0, 10, {
        SPRITE_QUAD(SPRITE_TRANS, -32, -32, 56, 128, PAGE, PALETTE(0), 8, 8, 8, 8),
        SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, 24, 23, 56, 128, PAGE, PALETTE(0), 8, 8, 8, 8),
        SPRITE_QUAD(SPRITE_TRANS, -15, -32, 64, 128, PAGE, PALETTE(0), 16, 16, 8, 8),
        SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -1, 23, 64, 128, PAGE, PALETTE(0), 16, 16, 8, 8),
        SPRITE_QUAD(SPRITE_TRANS, 16, -24, 80, 128, PAGE, PALETTE(0), 8, 8, 8, 8),
        SPRITE_QUAD(SPRITE_TRANS, -32, -8, 104, 128, PAGE, PALETTE(0), 8, 8, 8, 8),
        SPRITE_QUAD(SPRITE_TRANS, 24, -8, 112, 128, PAGE, PALETTE(0), 8, 8, 8, 8),
        SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -32, -1, 112, 128, PAGE, PALETTE(0), 8, 8, 8, 8),
        SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, 24, -1, 104, 128, PAGE, PALETTE(0), 8, 8, 8, 8),
        SPRITE_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -24, 15, 80, 128, PAGE, PALETTE(0), 8, 8, 8, 8),
    }},
};

SpriteRenderDesc g_MagicStar = {(SpriteAnim*)&g_MagicStarFrames, {128, 128, 128, SPRITE_POLY}};
ModelRenderDesc g_MagicRing = {
    g_OnpaRingModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
SVECTOR g_MagicRingRotation = {0x400, 0, 0};
