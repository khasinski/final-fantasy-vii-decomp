//! PSYQ=3.3 CC1=2.6.3
#include "phoenix.h"

extern s32 g_MagicRayAngle;

void MagicDrawRay(void);

// One ray a frame, at least a quarter of the circle from the last.
void MagicAddRays(void) {
    MagicSpriteEffect* effect = CURRENT_EFFECT;
    MagicSpriteEffect* ray;
    s32 count;
    s32 turn;

    if (!g_BattlePaused) {
        for (count = ((effect->frame * 256) & 0xFF) + 256; count >= 256; count -= 256) {
            ray = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRay)];
            ray->pos = effect->pos;
            ray->velocity.vx = 0;
            ray->velocity.vy = 0;
            turn = (rand() & 0x7FF) + 1024;
            ray->velocity.vz = g_MagicRayAngle = (turn + g_MagicRayAngle) & 0xFFF;
            ray->scale = rand() % 200 + 100;
            ray->spin = rand() % 48 + 16;
            if (rand() & 1) {
                ray->spin = -ray->spin;
            }
        }
        effect->frame++;
        if (effect->frame >= 54) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
