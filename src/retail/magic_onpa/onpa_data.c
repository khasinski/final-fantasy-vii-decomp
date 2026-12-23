//! PSYQ=3.3 CC1=2.6.3
// The animations, descriptors and settings of the effect onpa, after its pictures and models.
#include "../magic/effect_data.h"

extern s32 g_OnpaRingModel[];

struct {
    s32 mark;
    s32 frameCount;
    SPRITE_FRAME_OF(1) frame0;
    SPRITE_FRAME_OF(4) frame1to3[3];
    SPRITE_FRAME_OF(6) frame4;
    SPRITE_FRAME_OF(10) frame5;
} g_MagicStarFrames = {
#include "../magic/anim_star_6.h"
};

SpriteRenderDesc g_MagicStar = {(SpriteAnim*)&g_MagicStarFrames, {128, 128, 128, SPRITE_POLY}};
ModelRenderDesc g_MagicRing = {
    g_OnpaRingModel, MODEL_SEMI_TRANS | MODEL_NO_CULL | MODEL_DEPTH_CUE, 0, 0, TPAGE(0, 1, 0, 0), 0,
};
SVECTOR g_MagicRingRotation = {0x400, 0, 0};
