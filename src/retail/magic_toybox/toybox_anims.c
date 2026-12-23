//! PSYQ=3.3 CC1=2.6.3
// Animations of the effect toybox.
#include "../magic/effect_data.h"
struct {
    s32 mark;
    s32 frameCount;
    SPRITE_FRAME_OF(4) frame0to9[10];
    SPRITE_FRAME_OF(3) frame10;
    SPRITE_FRAME_OF(2) frame11;
} g_ToyboxDustAnim = {
#include "../magic/anim_puff_12.h"
};
