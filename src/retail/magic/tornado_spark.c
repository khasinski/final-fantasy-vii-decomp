//! PSYQ=3.3 CC1=2.6.3
#include "tornado_trail.h"

MagicTrail* MagicNewSpark(void) {
    s32 i;

    for (i = 0; i < TRAIL_COUNT; i++) {
        if (g_MagicSparks[i].state == EFFECT_DONE) {
            g_MagicSparks[i].state = 0;
            g_MagicSparks[i].frame = 0;
            g_MagicSparks[i].head = 0;
            return &g_MagicSparks[i];
        }
    }
    return NULL;
}

// Three steps along the spiral, then a sprite on each of the last positions.
void MagicDrawSpark(MagicTrail* trail) {
    SVECTOR* point = TRAIL_POINT;
    SVECTOR* angles = TRAIL_ANGLES;
    MATRIX* rotation = (MATRIX*)0x1F800010;
    s32 i;
    s32 count;
    s32 index;
    s32 depth;

    if (!g_BattlePaused) {
        for (i = 0; i < 3; i++) {
            STEP_TRAIL(trail, point, angles, rotation);
        }
    }
    count = trail->frame;
    if (count > 5) {
        count = 5;
    }
    index = (trail->head - count) & (TRAIL_POINTS - 1);
    for (i = 1; i < count; i++) {
#ifdef WHIRL
        BattleSetBillboardMatrix(&trail->points[index], 0x1000, 0);
#else
        depth = BattleSetBillboardMatrix(&trail->points[index], 0x1000, 0)->t[2];
        if (depth > 0 && depth < 30000)
#endif
        {
            g_MagicSparkSprite.r = g_MagicSparkSprite.g = g_MagicSparkSprite.b =
                (u32)(i * 128 / 5 * g_MagicLevel) >> 12;
            g_MagicPrimBuffer = BattleEffectSpriteAdd(&g_MagicSparkSprite, g_cDb->ot, 12, g_MagicPrimBuffer);
        }
        index = (index + 1) & (TRAIL_POINTS - 1);
    }
    if (!g_BattlePaused) {
        if (++trail->frame > 50) {
            trail->state = EFFECT_DONE;
        }
    }
}
