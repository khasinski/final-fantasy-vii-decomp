//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define SPARK_COUNT 200
#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 active;
    s16 radius;
    s16 angle;
    s16 frame;
} MagicSpark;

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the target is; of the beam: its rotation
    s16 angle;
    s16 phase;
    s16 length;
    s16 growth;
    s16 target;
    s16 pad1E;
} MagicBubbleEffect;

extern MagicBubbleEffect g_BattleEffectSlots[];
extern MagicSpark g_MagicSparks[SPARK_COUNT];
extern CVECTOR g_BattleStageFarColor;
extern u_long g_MagicTexture[];

void MagicUpdateStream(void);
void MagicUpdateSparks(void);
void MagicDrawBeam(void);
void MagicDrawImpact(void);
void MagicSpawnPath(s32 target, s32 caster);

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
        child->velocity.vx = (effect->velocity.vx - effect->pos.vx) / 20;
        child->velocity.vy = 0;
        child->velocity.vz = (effect->velocity.vz - effect->pos.vz) / 20;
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
    if (effect->frame == 60) {
        BattleQueueTargetImpact(effect->target);
    }
    if (effect->frame == 30) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateStream)];
        child->pos.vx = effect->velocity.vx;
        child->pos.vy = effect->velocity.vy;
        child->pos.vz = effect->velocity.vz;
        child->phase = child->length = 0;
        g_BattleStageFarColor.r = g_BattleStageFarColor.g = 0;
        g_BattleStageFarColor.b = 32;
        BattleFixedPointRampUpdateInit(0x1000, 10);
    }
    if (effect->frame > 20 && effect->frame < 40) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawImpact)];
        child->pos.vx = effect->velocity.vx + rand() % 1400 - 700;
        child->pos.vy = effect->velocity.vy + rand() % 1400 - 700;
        child->pos.vz = effect->velocity.vz + rand() % 1400 - 700;
    }
    if (++effect->frame == 70) {
        BattleFixedPointRampUpdateInit(0, 10);
        effect->startFrame = EFFECT_DONE;
    }
}
