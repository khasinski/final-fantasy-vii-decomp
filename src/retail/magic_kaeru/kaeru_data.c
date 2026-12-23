//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect kaeru, after its pictures and models.
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)
#define PALETTE(row) getClut(128, 480 + (row))

static struct {
    s32 mark;
    s32 frameCount;
    SPRITE_FRAME_OF(4) frame0to9[10];
    SPRITE_FRAME_OF(3) frame10;
    SPRITE_FRAME_OF(2) frame11;
} s_PuffAnim = {
    SPRITE_ANIM_MARK, 12,
    {
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 0, 0, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 32, 0, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 0, 32, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 32, 32, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 64, 0, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 96, 0, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 64, 32, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 96, 32, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 128, 0, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 160, 0, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 128, 32, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 160, 32, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 192, 0, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 224, 0, PAGE(1, 768, 0), PALETTE(0), 32, 31, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 192, 32, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 224, 32, PAGE(1, 768, 0), PALETTE(0), 32, 31, 32, 32),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 0, 64, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 32, 64, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 0, 96, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 32, 96, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 64, 64, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 96, 64, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 64, 96, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 96, 96, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 128, 64, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 160, 64, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 128, 96, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 160, 96, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 192, 64, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 224, 64, PAGE(1, 768, 0), PALETTE(0), 32, 31, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 192, 96, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 224, 96, PAGE(1, 768, 0), PALETTE(0), 32, 31, 32, 32),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 0, 128, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 32, 128, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 0, 160, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 31),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 32, 160, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 31),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 64, 128, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 96, 128, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 64, 160, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 31),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 96, 160, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 31),
        }},
    },
    {0, 3, {
        SPRITE_QUAD(SPRITE_TRANS, -32, -32, 128, 128, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
        SPRITE_QUAD(SPRITE_TRANS, -32, 0, 128, 160, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 31),
        SPRITE_QUAD(SPRITE_TRANS, 0, 0, 160, 160, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 31),
    }},
    {0, 2, {
        SPRITE_QUAD(SPRITE_TRANS, -32, -32, 192, 128, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
        SPRITE_QUAD(SPRITE_TRANS, -32, 0, 192, 160, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 31),
    }},
};

static SPRITE_ANIM_OF(1, 5) s_StarAnim = {
    SPRITE_ANIM_MARK, 1, {
        {0, 5, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -128, 32, 0, PAGE(1, 832, 0), PALETTE(1), 96, 96, 64, 64),
            SPRITE_QUAD(SPRITE_TRANS, -32, -64, 32, 64, PAGE(1, 832, 0), PALETTE(1), 96, 96, 64, 64),
            SPRITE_QUAD(SPRITE_TRANS, -64, 0, 0, 128, PAGE(1, 832, 0), PALETTE(1), 64, 64, 64, 64),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 64, 128, PAGE(1, 832, 0), PALETTE(1), 64, 64, 64, 64),
            SPRITE_QUAD(SPRITE_TRANS, -64, 64, 0, 192, PAGE(1, 832, 0), PALETTE(1), 96, 96, 64, 63),
        }},
    },
};

SpriteRenderDesc g_MagicPuff = {(SpriteAnim*)&s_PuffAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
SpriteRenderDesc g_MagicStar = {(SpriteAnim*)&s_StarAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
VECTOR g_MagicForward = {0, 0, -0x1000};
