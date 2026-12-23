//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    union {
        VECTOR direction;
        s16 params[8]; // of the spawner; [2]: size
    } u;
    s16 scale;
    s16 speed;
} MagicIceEffect;

extern MagicIceEffect g_BattleEffectSlots[];
void MagicDrawNeedle(void);

// Eight every frame, all over the upper half of the target.
void MagicSpawnNeedles(void) {
    VECTOR direction;
    MagicIceEffect* effect = CURRENT_EFFECT;
    MagicIceEffect* child;
    s32 distance;
    s32 size;
    s16 reach;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame > 0 && effect->frame < 10) {
        size = 11200;
        reach = effect->u.params[2] >> 1;
        for (i = 0; i < 8; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawNeedle)];
            direction.vx = rand() % 4096 - 2048;
            direction.vy = -(rand() % 2048);
            direction.vz = rand() % 4096 - 2048;
            VectorNormal(&direction, &direction);
            distance = reach + rand() % (reach >> 1);
            child->pos.vx = effect->pos.vx + ((distance * direction.vx) >> 12);
            child->pos.vy = (distance * direction.vy) >> 12;
            child->pos.vz = effect->pos.vz + ((distance * direction.vz) >> 12);
            child->u.direction = direction;
            child->scale = (size * (rand() % 4352 + 2560)) >> 12;
            child->speed = rand() % 210 + 130;
        }
    }
    if (effect->frame >= 16) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}
