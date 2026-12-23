//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect club2, after its pictures and models.
#include "../magic/effect_data.h"

#define PAGE TPAGE(0, 1, 768, 256)
#define PALETTE(row) getClut(112, 500 + (row))

extern s32 g_Club2ClubModel1[];
extern s32 g_Club2ClubModel2[];
extern s32 g_Club2ClubModel3[];
extern s32 g_Club2ClubModel4[];
extern s32 g_Club2ClubModel5[];
extern s32 g_Club2ClubModel6[];
extern s32 g_Club2SwirlModel1[];
extern s32 g_Club2SwirlModel2[];
extern s32 g_Club2SwirlModel3[];
extern s32 g_Club2SwirlModel4[];
extern s32 g_Club2SwirlModel5[];
extern s32 g_Club2SwirlModel6[];
extern s32 g_Club2SwirlModel7[];
extern s32 g_Club2SwirlModel8[];
extern s32 g_Club2SwirlModel9[];
extern s32 g_Club2SwirlModel10[];
extern SpriteAnim g_Club2RayAnim;
extern SpriteAnim g_Club2ThinRayAnim;

static struct {
    s32 mark;
    s32 frameCount;
    SPRITE_FRAME_OF(1) frame0;
    SPRITE_FRAME_OF(4) frame1to3[3];
    SPRITE_FRAME_OF(6) frame4;
    SPRITE_FRAME_OF(10) frame5;
} s_SparkAnim = {
    SPRITE_ANIM_MARK, 6,
    SPRITE_PLAIN_FRAME(SPRITE_TRANS, -8, -8, 184, 136, PAGE, PALETTE(0), 16, 16),
    {
        {0, 4, {
            SPRITE_PLAIN_QUAD(SPRITE_TRANS, -32, -32, 0, 128, PAGE, PALETTE(0), 56, 32),
            SPRITE_PLAIN_QUAD(SPRITE_TRANS, 24, -24, 56, 136, PAGE, PALETTE(0), 8, 24),
            SPRITE_PLAIN_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -32, -1, 56, 136, PAGE, PALETTE(0), 8, 24),
            SPRITE_PLAIN_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -24, -1, 0, 128, PAGE, PALETTE(0), 56, 32),
        }},
        {0, 4, {
            SPRITE_PLAIN_QUAD(SPRITE_TRANS, -32, -24, 64, 136, PAGE, PALETTE(0), 64, 24),
            SPRITE_PLAIN_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -32, -1, 64, 136, PAGE, PALETTE(0), 64, 24),
            SPRITE_PLAIN_QUAD(SPRITE_TRANS, -8, -32, 88, 128, PAGE, PALETTE(0), 16, 8),
            SPRITE_PLAIN_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -8, 23, 88, 128, PAGE, PALETTE(0), 16, 8),
        }},
        {0, 4, {
            SPRITE_PLAIN_QUAD(SPRITE_TRANS, -32, -32, 128, 128, PAGE, PALETTE(0), 56, 32),
            SPRITE_PLAIN_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -24, -1, 128, 128, PAGE, PALETTE(0), 56,
                32),
            SPRITE_PLAIN_QUAD(SPRITE_TRANS, 24, -8, 184, 152, PAGE, PALETTE(0), 8, 8),
            SPRITE_PLAIN_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -32, -1, 184, 152, PAGE, PALETTE(0), 8, 8),
        }},
    },
    {0, 6, {
        SPRITE_PLAIN_QUAD(SPRITE_TRANS, -24, -32, 200, 128, PAGE, PALETTE(0), 55, 32),
        SPRITE_PLAIN_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -32, -1, 200, 128, PAGE, PALETTE(0), 55, 32),
        SPRITE_PLAIN_QUAD(SPRITE_TRANS, -32, -8, 192, 152, PAGE, PALETTE(0), 8, 8),
        SPRITE_PLAIN_QUAD(SPRITE_TRANS, -32, -32, 192, 128, PAGE, PALETTE(0), 8, 8),
        SPRITE_PLAIN_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, 24, 23, 192, 128, PAGE, PALETTE(0), 8, 8),
        SPRITE_PLAIN_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, 24, -1, 192, 152, PAGE, PALETTE(0), 8, 8),
    }},
    {0, 10, {
        SPRITE_PLAIN_QUAD(SPRITE_TRANS, -32, -32, 56, 128, PAGE, PALETTE(0), 8, 8),
        SPRITE_PLAIN_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, 24, 23, 56, 128, PAGE, PALETTE(0), 8, 8),
        SPRITE_PLAIN_QUAD(SPRITE_TRANS, -15, -32, 64, 128, PAGE, PALETTE(0), 16, 8),
        SPRITE_PLAIN_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -1, 23, 64, 128, PAGE, PALETTE(0), 16, 8),
        SPRITE_PLAIN_QUAD(SPRITE_TRANS, 16, -24, 80, 128, PAGE, PALETTE(0), 8, 8),
        SPRITE_PLAIN_QUAD(SPRITE_TRANS, -32, -8, 104, 128, PAGE, PALETTE(0), 8, 8),
        SPRITE_PLAIN_QUAD(SPRITE_TRANS, 24, -8, 112, 128, PAGE, PALETTE(0), 8, 8),
        SPRITE_PLAIN_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -32, -1, 112, 128, PAGE, PALETTE(0), 8, 8),
        SPRITE_PLAIN_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, 24, -1, 104, 128, PAGE, PALETTE(0), 8, 8),
        SPRITE_PLAIN_QUAD(SPRITE_FLIP_U | SPRITE_FLIP_V | SPRITE_TRANS, -24, 15, 80, 128, PAGE, PALETTE(0), 8, 8),
    }},
};

s32* g_MagicClubModels[6] = {
    g_Club2ClubModel1, g_Club2ClubModel2, g_Club2ClubModel3, g_Club2ClubModel4, g_Club2ClubModel5, g_Club2ClubModel6,
};
s32* g_MagicSwirlModels[10] = {
    g_Club2SwirlModel1, g_Club2SwirlModel2, g_Club2SwirlModel3, g_Club2SwirlModel4, g_Club2SwirlModel5,
    g_Club2SwirlModel6, g_Club2SwirlModel7, g_Club2SwirlModel8, g_Club2SwirlModel9, g_Club2SwirlModel10,
};
VECTOR g_MagicRayForward = {0, 0x1000, 0};
VECTOR g_MagicFaceForward = {0, 0, -0x1000};
VECTOR g_MagicCardForward = {0, 0, -0x1000};
VECTOR g_MagicCardAxis = {0x1000, 0, 0};
SpriteRenderDesc g_MagicRay = {&g_Club2RayAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
SpriteRenderDesc g_MagicThinRay = {&g_Club2ThinRayAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
SpriteRenderDesc g_MagicSpark = {(SpriteAnim*)&s_SparkAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
