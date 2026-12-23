//! PSYQ=3.3 CC1=2.6.3
// Animations and descriptors of the effect todo.
#include "../magic/effect_data.h"
static struct {
    s32 mark;
    s32 frameCount;
    SPRITE_FRAME_OF(4) frame0to9[10];
    SPRITE_FRAME_OF(3) frame10;
    SPRITE_FRAME_OF(2) frame11;
} s_PuffAnim = {
#include "../magic/anim_puff_12.h"
};

SpriteRenderDesc g_MagicPuff = {(SpriteAnim*)&s_PuffAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
