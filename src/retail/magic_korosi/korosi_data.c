//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect korosi, after its pictures and models.
#include "../magic/effect_data.h"

static struct {
    s32 mark;
    s32 frameCount;
    SPRITE_FRAME_OF(4) frame0to10[11];
    SPRITE_FRAME_OF(2) frame11;
} s_StabAnim = {
    SPRITE_ANIM_MARK, 12,
    {
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 0, 0, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 32, 0, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 0, 32, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 32, 32, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 32, 32, 32),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 64, 0, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 96, 0, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 64, 32, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 96, 32, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 32, 32, 32),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 128, 0, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 160, 0, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 128, 32, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 160, 32, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 32, 32, 32),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 192, 0, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 224, 0, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 31, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 192, 32, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 224, 32, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 31, 32, 32),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 0, 64, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 32, 64, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 0, 96, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 32, 96, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 32, 32, 32),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 64, 64, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 96, 64, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 64, 96, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 96, 96, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 32, 32, 32),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 128, 64, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 160, 64, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 128, 96, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 160, 96, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 32, 32, 32),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 192, 64, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 224, 64, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 31, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 192, 96, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 224, 96, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 31, 32, 32),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 0, 128, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 32, 128, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 0, 160, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 32, 32, 31),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 32, 160, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 32, 32, 31),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 64, 128, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 96, 128, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 64, 160, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 32, 32, 31),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 96, 160, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 32, 32, 31),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 128, 128, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 160, 128, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 128, 160, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 32, 32, 31),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 160, 160, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 32, 32, 31),
        }},
    },
    {0, 2, {
        SPRITE_QUAD(SPRITE_TRANS, -32, -32, 192, 128, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 32, 32, 32),
        SPRITE_QUAD(SPRITE_TRANS, -32, 0, 192, 160, TPAGE(0, 1, 832, 0), getClut(128, 480), 32, 32, 32, 31),
    }},
};

static SPRITE_ANIM_OF(1, 8) s_SkullAnim = {
    SPRITE_ANIM_MARK, 1, {
        {0, 8, {
            SPRITE_QUAD(SPRITE_TRANS, -64, -96, 0, 0, TPAGE(1, 2, 768, 0), getClut(768, 255), 64, 64, 64, 64),
            SPRITE_QUAD(SPRITE_TRANS, 0, -96, 64, 0, TPAGE(1, 2, 768, 0), getClut(768, 255), 64, 64, 64, 64),
            SPRITE_QUAD(SPRITE_TRANS, -64, -32, 0, 64, TPAGE(1, 2, 768, 0), getClut(768, 255), 64, 64, 64, 64),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 64, 64, TPAGE(1, 2, 768, 0), getClut(768, 255), 64, 64, 64, 64),
            SPRITE_QUAD(SPRITE_TRANS, -64, 32, 0, 128, TPAGE(1, 2, 768, 0), getClut(768, 255), 64, 64, 64, 64),
            SPRITE_QUAD(SPRITE_TRANS, 0, 32, 64, 128, TPAGE(1, 2, 768, 0), getClut(768, 255), 64, 64, 64, 64),
            SPRITE_QUAD(SPRITE_TRANS, -64, 96, 0, 192, TPAGE(1, 2, 768, 0), getClut(768, 255), 64, 64, 63, 62),
            SPRITE_QUAD(SPRITE_TRANS, 0, 96, 64, 192, TPAGE(1, 2, 768, 0), getClut(768, 255), 64, 64, 63, 62),
        }},
    },
};

VECTOR g_MagicForward = {0, 0, -0x1000};
VECTOR g_MagicStabOffsets[3] = {{128, -3078, 0}, {-0x800, 0x800, 0}, {1800, 0x200, 0}};
SpriteRenderDesc g_MagicSkull = {(SpriteAnim*)&s_SkullAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
SpriteRenderDesc g_MagicStab = {(SpriteAnim*)&s_StabAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
