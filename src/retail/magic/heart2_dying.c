//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 scale;
    s16 target;
    s16 pad18[4];
} MagicHeartEffect;

extern MagicHeartEffect g_BattleEffectSlots[];

void BattleModelDeactivate(u8 actor);

// The victim shrinks into the middle of the heart. Then its model is put back in place and switched off.
void MagicUpdateDying(void) {
    MagicHeartEffect* effect = CURRENT_EFFECT;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame >= 30) {
        g_BattleModels[effect->target].rootTrans = effect->pos;
        g_BattleModels[effect->target].scale = effect->scale;
        BattleModelDeactivate(effect->target);
        effect->startFrame = EFFECT_DONE;
        return;
    }
    g_BattleModels[effect->target].scale = effect->scale + -effect->scale * effect->frame / 30;
    g_BattleModels[effect->target].rootTrans.vx += effect->velocity.vx;
    g_BattleModels[effect->target].rootTrans.vy += effect->velocity.vy;
    g_BattleModels[effect->target].rootTrans.vz += effect->velocity.vz;
    effect->frame++;
}
