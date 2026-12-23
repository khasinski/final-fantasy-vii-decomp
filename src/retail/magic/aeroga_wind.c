//! PSYQ=3.3 CC1=2.6.3
// aeroga
#include "aeroga.h"

extern s16 g_MagicBrightness;
extern s16 g_MagicFinished;
extern s16 g_MagicSpiralHeights[SPIRAL_COUNT];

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
    if (effect->frame >= 0 && effect->frame < 16 && effect->frame % 2 == 0) {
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
    if (effect->frame == 50) {
        BattleQueueTargetImpact(effect->targetIndex);
    }
    if (effect->frame >= 45) {
        g_MagicBrightness--;
    }
    if (++effect->frame == 60) {
        g_MagicFinished = 1;
        effect->startFrame = EFFECT_DONE;
    }
}
