//! PSYQ=3.3 CC1=2.6.3
#include "gospel.h"

#define BURST_RANGE 800

void MagicDrawBurst(void);

void MagicUpdateTarget(void) {
    MagicGospelEffect* effect = CURRENT_EFFECT;
    MagicGospelEffect* burst;
    s32 offset;
    s32 i;

    if (!g_BattlePaused) {
        for (i = 0; i < 1; i++) {
            burst = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBurst)];
            burst->startFrame = rand() % 3;
            burst->pos.vx = effect->pos.vx - (BURST_RANGE - rand() % (BURST_RANGE * 2));
            burst->pos.vy = effect->pos.vy - (BURST_RANGE - rand() % (BURST_RANGE * 2));
            burst->pos.vz = effect->pos.vz - (BURST_RANGE - rand() % (BURST_RANGE * 2));
            burst->size = rand() % 2048 + 6144;
        }
        effect->frame++;
        if (effect->frame >= 15) {
            BattleQueueTargetImpact(effect->startFrame);
            effect->startFrame = EFFECT_DONE;
        }
    }
}
