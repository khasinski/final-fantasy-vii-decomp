//! PSYQ=3.3 CC1=2.6.3
// Animations of the effect death.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 2, 832, 0)
#define PALETTE(row) getClut(128, 481 + (row))

struct {
    s32 mark;
    s32 frameCount;
    SPRITE_FRAME_OF(4) frame0to10[11];
    SPRITE_FRAME_OF(2) frame11;
} g_DeathSkullOutAnim = {
    SPRITE_ANIM_MARK, 12,
    {
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 0, 0, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 32, 0, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 0, 32, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 32, 32, PAGE, PALETTE(0), 32, 32, 32, 32),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 64, 0, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 96, 0, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 64, 32, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 96, 32, PAGE, PALETTE(0), 32, 32, 32, 32),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 128, 0, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 160, 0, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 128, 32, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 160, 32, PAGE, PALETTE(0), 32, 32, 32, 32),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 192, 0, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 224, 0, PAGE, PALETTE(0), 32, 31, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 192, 32, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 224, 32, PAGE, PALETTE(0), 32, 31, 32, 32),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 0, 64, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 32, 64, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 0, 96, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 32, 96, PAGE, PALETTE(0), 32, 32, 32, 32),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 64, 64, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 96, 64, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 64, 96, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 96, 96, PAGE, PALETTE(0), 32, 32, 32, 32),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 128, 64, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 160, 64, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 128, 96, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 160, 96, PAGE, PALETTE(0), 32, 32, 32, 32),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 192, 64, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 224, 64, PAGE, PALETTE(0), 32, 31, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 192, 96, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 224, 96, PAGE, PALETTE(0), 32, 31, 32, 32),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 0, 128, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 32, 128, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 0, 160, PAGE, PALETTE(0), 32, 32, 32, 31),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 32, 160, PAGE, PALETTE(0), 32, 32, 32, 31),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 64, 128, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 96, 128, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 64, 160, PAGE, PALETTE(0), 32, 32, 32, 31),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 96, 160, PAGE, PALETTE(0), 32, 32, 32, 31),
        }},
        {0, 4, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 128, 128, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 160, 128, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 128, 160, PAGE, PALETTE(0), 32, 32, 32, 31),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 160, 160, PAGE, PALETTE(0), 32, 32, 32, 31),
        }},
    },
    {0, 2, {
        SPRITE_QUAD(SPRITE_TRANS, -32, -32, 192, 128, PAGE, PALETTE(0), 32, 32, 32, 32),
        SPRITE_QUAD(SPRITE_TRANS, -32, 0, 192, 160, PAGE, PALETTE(0), 32, 32, 32, 31),
    }},
};
