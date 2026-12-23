//! PSYQ=3.3 CC1=2.6.3
#include "aeroga.h"

#define SPAWN_FRAMES 16 // a spiral on every second one
#define FADE_FRAME 45
#define HIT_FRAME 50
#define WIND_FRAMES 60

extern s16 g_MagicSpiralHeights[SPIRAL_COUNT];

// The wind around one target: starts the spirals at different heights and lets all of them fade together.
void MagicUpdateWind(void) {
    MagicWindEffect* effect = CURRENT_EFFECT;
    MagicWindEffect* spiral;
    s32 row;
    s16 height;
    s32 jitter;

    MagicDrawStrips();
    if (g_BattlePaused) {
        return;
    }
    if (effect->frame >= 0 && effect->frame < SPAWN_FRAMES && effect->frame % 2 == 0) {
        spiral = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSpiral)];
        row = g_MagicSpiralHeights[effect->frame >> 1];
        height = row << 7;
        spiral->pos.vx = effect->target.vx;
        jitter = rand();
        spiral->pos.vy = effect->target.vy + height;
        spiral->pos.vy = jitter % 100 + spiral->pos.vy - 562;
        spiral->pos.vz = effect->target.vz;
        spiral->radius = ((rsin(height * 2) * 600) >> 12) + 200;
        spiral->growth = ((rsin(height * 2) * 5) >> 12) + 5;
        spiral->angle = rand() % 4096;
    }
    if (effect->frame == HIT_FRAME) {
        BattleQueueTargetImpact(effect->targetIndex);
    }
    if (effect->frame >= FADE_FRAME) {
        g_MagicBrightness--;
    }
    if (++effect->frame == WIND_FRAMES) {
        g_MagicFinished = 1;
        effect->startFrame = EFFECT_DONE;
    }
}
