//! PSYQ=3.3 CC1=2.6.3
// Data of the effect h_blow between its pictures and models.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 832, 0)
#define PALETTE(row) getClut(128, 481 + (row))

struct {
    s32 mark;
    s32 frameCount;
    SPRITE_FRAME_OF(2) frame0;
    SPRITE_FRAME_OF(3) frame1to3[3];
    SPRITE_FRAME_OF(4) frame4to7[4];
    SPRITE_FRAME_OF(3) frame8;
    SPRITE_FRAME_OF(2) frame9;
} g_MagicSmokeFrames = {
    SPRITE_ANIM_MARK, 10,
    {0, 2, {
        SPRITE_QUAD(0, -16, -32, 0, 96, PAGE, PALETTE(0), 32, 32, 32, 32),
        SPRITE_QUAD(0, -16, -64, 0, 64, PAGE, PALETTE(0), 32, 32, 32, 32),
    }},
    {
        {0, 3, {
            SPRITE_QUAD(0, -16, -32, 32, 96, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(0, -16, -64, 32, 64, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(0, -16, -96, 32, 32, PAGE, PALETTE(0), 32, 32, 32, 32),
        }},
        {0, 3, {
            SPRITE_QUAD(0, -16, -32, 64, 96, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(0, -16, -64, 64, 64, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(0, -16, -96, 64, 32, PAGE, PALETTE(0), 32, 32, 32, 32),
        }},
        {0, 3, {
            SPRITE_QUAD(0, -16, -32, 96, 96, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(0, -16, -64, 96, 64, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(0, -16, -96, 96, 32, PAGE, PALETTE(0), 32, 32, 32, 32),
        }},
    },
    {
        {0, 4, {
            SPRITE_QUAD(0, -16, -32, 128, 96, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(0, -16, -64, 128, 64, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(0, -16, -96, 128, 32, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(0, -16, -128, 128, 0, PAGE, PALETTE(0), 32, 32, 32, 32),
        }},
        {0, 4, {
            SPRITE_QUAD(0, -16, -32, 160, 96, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(0, -16, -64, 160, 64, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(0, -16, -96, 160, 32, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(0, -16, -128, 160, 0, PAGE, PALETTE(0), 32, 32, 32, 32),
        }},
        {0, 4, {
            SPRITE_QUAD(0, -16, -32, 192, 96, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(0, -16, -64, 192, 64, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(0, -16, -96, 192, 32, PAGE, PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(0, -16, -128, 192, 0, PAGE, PALETTE(0), 32, 32, 32, 32),
        }},
        {0, 4, {
            SPRITE_QUAD(0, -16, -128, 224, 0, PAGE, PALETTE(0), 32, 31, 32, 32),
            SPRITE_QUAD(0, -16, -96, 224, 32, PAGE, PALETTE(0), 32, 31, 32, 32),
            SPRITE_QUAD(0, -16, -64, 224, 64, PAGE, PALETTE(0), 32, 31, 32, 32),
            SPRITE_QUAD(0, -16, -32, 224, 96, PAGE, PALETTE(0), 32, 31, 32, 32),
        }},
    },
    {0, 3, {
        SPRITE_QUAD(0, -16, -128, 0, 128, PAGE, PALETTE(0), 32, 32, 32, 32),
        SPRITE_QUAD(0, -16, -96, 0, 160, PAGE, PALETTE(0), 32, 32, 32, 32),
        SPRITE_QUAD(0, -16, -64, 0, 192, PAGE, PALETTE(0), 32, 32, 32, 32),
    }},
    {0, 2, {
        SPRITE_QUAD(0, -16, -96, 32, 160, PAGE, PALETTE(0), 32, 32, 32, 32),
        SPRITE_QUAD(0, -16, -64, 32, 192, PAGE, PALETTE(0), 32, 32, 32, 32),
    }},
};
