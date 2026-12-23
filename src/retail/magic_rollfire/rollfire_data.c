//! PSYQ=3.3 CC1=2.6.3
// Animations, descriptors and settings of the effect rollfire.
#include "../magic/effect_data.h"

#define PAGE(blend, x, y) TPAGE(0, blend, x, y)
#define PALETTE(row) getClut(128, 480 + (row))

typedef struct MagicRollScratch MagicRollScratch;

static struct {
    s32 mark;
    s32 frameCount;
    SPRITE_FRAME_OF(4) frame0;
    SPRITE_FRAME_OF(6) frame1to4[4];
    SPRITE_FRAME_OF(7) frame5to6[2];
    SPRITE_FRAME_OF(6) frame7to8[2];
    SPRITE_FRAME_OF(2) frame9;
} s_FlameAnim = {
    SPRITE_ANIM_MARK, 10,
    {0, 4, {
        SPRITE_QUAD(SPRITE_TRANS, -32, -32, 0, 64, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
        SPRITE_QUAD(SPRITE_TRANS, 0, -32, 32, 64, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
        SPRITE_QUAD(SPRITE_TRANS, -32, 0, 0, 96, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
        SPRITE_QUAD(SPRITE_TRANS, 0, 0, 32, 96, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
    }},
    {
        {0, 6, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -64, 64, 32, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -64, 96, 32, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 64, 64, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 96, 64, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 64, 96, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 96, 96, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
        }},
        {0, 6, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -64, 128, 32, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -64, 160, 32, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 128, 64, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 160, 64, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 128, 96, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 160, 96, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
        }},
        {0, 6, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -64, 192, 32, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -64, 224, 32, PAGE(1, 768, 0), PALETTE(0), 32, 31, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 192, 64, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 224, 64, PAGE(1, 768, 0), PALETTE(0), 32, 31, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 192, 96, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 224, 96, PAGE(1, 768, 0), PALETTE(0), 32, 31, 32, 32),
        }},
        {0, 6, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -64, 0, 160, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -64, 32, 160, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 0, 192, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 32, 192, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 0, 224, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 31),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 32, 224, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 31),
        }},
    },
    {
        {0, 7, {
            SPRITE_QUAD(SPRITE_TRANS, -32, -64, 64, 160, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -64, 96, 160, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -96, 96, 128, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 64, 192, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 96, 192, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 64, 224, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 31),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 96, 224, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 31),
        }},
        {0, 7, {
            SPRITE_QUAD(SPRITE_TRANS, 0, -96, 160, 128, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -64, 160, 160, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 160, 192, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 128, 192, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 160, 224, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 31),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 128, 224, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 31),
            SPRITE_QUAD(SPRITE_TRANS, -32, -64, 128, 160, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
        }},
    },
    {
        {0, 6, {
            SPRITE_QUAD(SPRITE_TRANS, 0, -96, 224, 128, PAGE(1, 768, 0), PALETTE(0), 32, 31, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -64, 224, 160, PAGE(1, 768, 0), PALETTE(0), 32, 31, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 224, 192, PAGE(1, 768, 0), PALETTE(0), 32, 31, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 192, 192, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 192, 224, PAGE(1, 768, 0), PALETTE(0), 32, 32, 32, 31),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 224, 224, PAGE(1, 768, 0), PALETTE(0), 32, 31, 32, 31),
        }},
        {0, 6, {
            SPRITE_QUAD(SPRITE_TRANS, 0, -96, 32, 0, PAGE(1, 832, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -64, 32, 32, PAGE(1, 832, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, -32, 32, 64, PAGE(1, 832, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, -32, 0, 64, PAGE(1, 832, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, -32, 0, 0, 96, PAGE(1, 832, 0), PALETTE(0), 32, 32, 32, 32),
            SPRITE_QUAD(SPRITE_TRANS, 0, 0, 32, 96, PAGE(1, 832, 0), PALETTE(0), 32, 32, 32, 32),
        }},
    },
    {0, 2, {
        SPRITE_QUAD(SPRITE_TRANS, 0, -64, 96, 32, PAGE(1, 832, 0), PALETTE(0), 32, 31, 32, 32),
        SPRITE_QUAD(SPRITE_TRANS, 0, -32, 96, 64, PAGE(1, 832, 0), PALETTE(0), 32, 31, 32, 32),
    }},
};

SpriteRenderDesc g_MagicFlame = {(SpriteAnim*)&s_FlameAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
SVECTOR* g_MagicFlamePos = (SVECTOR*)getScratchAddr(0);
SVECTOR g_MagicNozzles[4] = {{-300, 150, 0}, {-50, 300, 0}, {50, 300, 0}, {300, 150, 0}};
MagicRollScratch* g_MagicScratch = (MagicRollScratch*)getScratchAddr(0);
