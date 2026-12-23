//! PSYQ=3.3 CC1=2.6.3
#include "awa.h"

#define FLIGHT_FRAMES 20 // of the bubbles and the beam
#define STREAM_FRAME 30
#define HIT_FRAME 60
#define ATTACK_FRAMES 70

void MagicUpdateStream(void);
void MagicUpdateSparks(void);
void MagicDrawBeam(void);

// Bubbles and a beam go from the caster to the target, where a stream of water stands up.
void MagicUpdatePath(void) {
    MagicBubbleEffect* effect = CURRENT_EFFECT;
    MagicBubbleEffect* child;
    SVECTOR distance;
    s16 angle;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        angle = ratan2(effect->velocity.vx - effect->pos.vx, effect->velocity.vz - effect->pos.vz);
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSparks)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        child->velocity.vx = (effect->velocity.vx - effect->pos.vx) / FLIGHT_FRAMES;
        child->velocity.vy = 0;
        child->velocity.vz = (effect->velocity.vz - effect->pos.vz) / FLIGHT_FRAMES;
        child->angle = angle;
        child->growth = 0;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBeam)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        child->velocity.vz = 0x400;
        child->velocity.vy = angle - 0x400;
        distance.vx = effect->velocity.vx - effect->pos.vx;
        distance.vz = effect->velocity.vz - effect->pos.vz;
        child->length =
            (s16)SquareRoot0(distance.vx * distance.vx + distance.vz * distance.vz) * 0x1500 / 2800;
        child->growth = 0;
    }
    if (effect->frame == HIT_FRAME) {
        BattleQueueTargetImpact(effect->target);
    }
    if (effect->frame == STREAM_FRAME) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateStream)];
        child->pos.vx = effect->velocity.vx;
        child->pos.vy = effect->velocity.vy;
        child->pos.vz = effect->velocity.vz;
        child->phase = child->length = 0;
        g_BattleStageFarColor.r = g_BattleStageFarColor.g = 0;
        g_BattleStageFarColor.b = 32;
        BattleFixedPointRampUpdateInit(0x1000, 10);
    }
    if (effect->frame > FLIGHT_FRAMES && effect->frame < FLIGHT_FRAMES * 2) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawImpact)];
        child->pos.vx = effect->velocity.vx + rand() % 1400 - 700;
        child->pos.vy = effect->velocity.vy + rand() % 1400 - 700;
        child->pos.vz = effect->velocity.vz + rand() % 1400 - 700;
    }
    if (++effect->frame == ATTACK_FRAMES) {
        BattleFixedPointRampUpdateInit(0, 10);
        effect->startFrame = EFFECT_DONE;
    }
}
