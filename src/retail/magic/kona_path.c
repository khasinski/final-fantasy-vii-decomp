//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the target is
    s16 angle;
    s16 radius;
    s16 speed;
    s16 kind;
    s16 target;
    s16 caster;
} MagicPowderEffect;

extern MagicPowderEffect g_BattleEffectSlots[];

void MagicDrawRing(void);
void MagicUpdateThread(void);

void MagicUpdatePath(void) {
    MagicPowderEffect* effect = CURRENT_EFFECT;
    MagicPowderEffect* child;
    SVECTOR unused;
    SVECTOR distance;
    SVECTOR unused2[4];

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateThread)];
        child->angle = ratan2(effect->velocity.vx - effect->pos.vx, effect->velocity.vz - effect->pos.vz);
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        distance.vx = effect->velocity.vx - child->pos.vx;
        distance.vz = effect->velocity.vz - child->pos.vz;
        child->speed = SquareRoot0(distance.vx * distance.vx + distance.vz * distance.vz) / 24;
    }
    if (effect->frame == 70) {
        BattleQueueTargetImpact(effect->target);
    }
    if (effect->frame == 48) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRing)];
        child->pos.vx = effect->velocity.vx;
        child->pos.vy = effect->velocity.vy;
        child->pos.vz = effect->velocity.vz;
        BattlePlaySoundAtActor(0x19B, effect->target, 0);
    }
    if (++effect->frame == 80) {
        effect->startFrame = EFFECT_DONE;
    }
}
