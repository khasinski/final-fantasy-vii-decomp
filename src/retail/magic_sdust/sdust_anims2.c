//! PSYQ=3.3 CC1=2.6.3
// Animations of the effect sdust.
#include "../magic/effect_data.h"

struct {
    s32 mark;
    s32 frameCount;
    SPRITE_FRAME_OF(1) frame0;
    SPRITE_FRAME_OF(4) frame1to3[3];
    SPRITE_FRAME_OF(6) frame4;
    SPRITE_FRAME_OF(10) frame5;
} g_SdustHitAnim = {
#include "../magic/anim_spark_6.h"
};
