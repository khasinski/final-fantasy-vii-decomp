//! PSYQ=3.3 CC1=2.6.3
// Animations of the effect flame.
#include "../magic/effect_data.h"

static struct {
    s32 mark;
    s32 frameCount;
    SPRITE_FRAME_OF(4) frame0;
    SPRITE_FRAME_OF(6) frame1to4[4];
    SPRITE_FRAME_OF(7) frame5to6[2];
    SPRITE_FRAME_OF(6) frame7to8[2];
    SPRITE_FRAME_OF(2) frame9;
} s_FireAnim = {
#include "../magic/anim_fire_10.h"
};

SpriteRenderDesc g_MagicFire = {(SpriteAnim*)&s_FireAnim, {128, 128, 128, SPRITE_POLY_TRANS}};
SVECTOR* g_MagicFirePos = (SVECTOR*)getScratchAddr(0);
