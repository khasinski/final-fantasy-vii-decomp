//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the target is; of the slash: its rotation
    s16 target;
    s16 caster;
    s16 animation; // of a spark
    s16 heading;
    s16 pad1C[2];
} MagicBladeEffect;

extern MagicBladeEffect g_BattleEffectSlots[];

void BattleSpawnFloatingIconAtPart(s32 actor, s32 icon, s32 scale);
void MagicDrawSlash(void);
void MagicDrawSequence(void);
s32 MagicDrawBlade(void);

// The caster slashes, the blade flies to the target and sparks burst from the hit.
void MagicUpdateBlade(void) {
    MagicBladeEffect* effect = CURRENT_EFFECT;
    MagicBladeEffect* child;
    MATRIX matrix;
    SVECTOR offset;
    SVECTOR unused;
    s32 flag;
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSlash)];
        child->velocity.vx = 0;
        child->velocity.vy = ratan2(effect->velocity.vx - effect->pos.vx, effect->velocity.vz - effect->pos.vz);
        offset.vx = offset.vy = 0;
        offset.vz = 200;
        RotMatrixYXZ(&child->velocity, &matrix);
        matrix.t[0] = matrix.t[1] = matrix.t[2] = 0;
        SetRotMatrix(&matrix);
        SetTransMatrix(&matrix);
        RotTransSV(&offset, &offset, &flag);
        child->pos.vx = effect->pos.vx + offset.vx;
        child->pos.vy = effect->pos.vy + offset.vy;
        child->pos.vz = effect->pos.vz + offset.vz;
    }
    if (effect->frame == 2) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBlade)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        child->velocity.vx = (effect->velocity.vx - effect->pos.vx) / 12;
        child->velocity.vy = (effect->velocity.vy - effect->pos.vy) / 12;
        child->velocity.vz = (effect->velocity.vz - effect->pos.vz) / 12;
        child->heading = ratan2(effect->velocity.vx - effect->pos.vx, effect->velocity.vz - effect->pos.vz) + 0x400;
        child->caster = effect->caster;
    }
    if (effect->frame == 16) {
        BattleSpawnFloatingIconAtPart(effect->target, 9, 0x1000);
        BattleQueueTargetImpact(effect->target);
    }
    if (effect->frame >= 11 && effect->frame < 16) {
        for (i = 0; i < 2; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSequence)];
            BattleGetPartPosition(effect->target, g_BattleModels[effect->target].boneIndices[0], &child->pos);
            child->animation = rand() % 6;
        }
    }
    if (++effect->frame == 40) {
        effect->startFrame = EFFECT_DONE;
    }
}
