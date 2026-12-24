//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define PATH_FRAMES 40

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the target is
    s16 yaw;
    s16 pad16[2];
    s16 lift; // of a missile that leaves the tube
    s16 target;
    s16 pad1E;
} MagicMissileEffect;

extern MagicMissileEffect g_BattleEffectSlots[];

#define MISSILE_FAR_COLOR
#include "missile_draw.c"

void MagicUpdatePath(void) {
    MagicMissileEffect* effect = CURRENT_EFFECT;
    MagicMissileEffect* child;
    SVECTOR rotation; // unused, like the three below: left over, MagicUpdatePath in mizu.c has them for its stream
    SVECTOR speed;
    SVECTOR path;
    MATRIX matrix;
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawMissile)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        child->yaw = ratan2(effect->velocity.vx - effect->pos.vx, effect->velocity.vz - effect->pos.vz);
        child->velocity.vx = (effect->velocity.vx - effect->pos.vx) / 15;
        child->velocity.vy = (effect->velocity.vy - effect->pos.vy) / 15;
        child->velocity.vz = (effect->velocity.vz - effect->pos.vz) / 15;
        child->lift = 50;
    }
    if (effect->frame == MISSILE_FRAMES) {
        BattleQueueTargetImpact(effect->target);
    }
    if (effect->frame > MISSILE_FRAMES && effect->frame < MISSILE_FRAMES + 4) {
        for (i = 0; i < 2; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawImpact)];
            BattleGetPartPosition(effect->target, g_BattleModels[effect->target].boneIndices[0], &child->pos);
            child->pos.vx += rand() % 1000 - 500;
            child->pos.vy += rand() % 1000 - 500;
            child->pos.vz += rand() % 1000 - 500;
        }
    }
    if (++effect->frame == PATH_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
}
