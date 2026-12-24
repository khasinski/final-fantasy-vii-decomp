//! PSYQ=3.3 CC1=2.6.3

#include "shot.h"

void MagicDrawPuff(void);
void MagicDrawSpark(void);
void RotTransSV(SVECTOR* in, SVECTOR* out, long* flag);

// Three balls in a row, then the ring and a shower of sparks and smoke from the target.
void MagicUpdatePath(void) {
    MagicShotEffect* effect = CURRENT_EFFECT;
    MagicShotEffect* child;
    SVECTOR rotation;
    SVECTOR offset; // unused: left over, MagicUpdatePath in seed.c turns the place of its seeds in it
    SVECTOR direction;
    MATRIX matrix;
    long flag;
    s16 angle;
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
        BattleFixedPointRampUpdateInit(0x1000, 10);
    }
    if (effect->frame < 9 && effect->frame % 3 == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawShot)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        child->velocity.vx = (effect->velocity.vx - effect->pos.vx) / SHOT_FLIGHT_TRIPLE;
        child->velocity.vy = (effect->velocity.vy - effect->pos.vy) / SHOT_FLIGHT_TRIPLE;
        child->velocity.vz = (effect->velocity.vz - effect->pos.vz) / SHOT_FLIGHT_TRIPLE;
    }
    if (effect->frame == 20) {
        BattleQueueTargetImpact(effect->target);
    }
    if (effect->frame == 25) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPulse)];
        BattleGetPartPosition(effect->target, g_BattleModels[effect->target].boneIndices[0], &child->pos);
        BattlePlaySoundAtActor(0x189, effect->target, AKAO_PAN_CENTER);
    }
    if (effect->frame >= 19 && effect->frame < 38) {
        for (i = 0; i < 3; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpark)];
            BattleGetPartPosition(effect->target, g_BattleModels[effect->target].boneIndices[0], &child->pos);
            child->pos.vx += rand() % 1600 - 800;
            child->pos.vy += rand() % 1600 - 800;
            child->pos.vz += rand() % 1600 - 800;
            child->picture = rand() % 3;
            angle = rand() % 4096;
            direction.vx = (rcos(angle) * 120) >> 12;
            direction.vy = (rsin(angle) * 120) >> 12;
            direction.vz = 0;
            rotation.vx = rotation.vz = 0;
            rotation.vy = rand() % 4096;
            RotMatrixYXZ(&rotation, &matrix);
            matrix.t[0] = matrix.t[1] = matrix.t[2] = 0;
            SetRotMatrix(&matrix);
            SetTransMatrix(&matrix);
            RotTransSV(&direction, &child->velocity, &flag);
        }
    }
    if (effect->frame >= 19 && effect->frame < 28) {
        for (i = 0; i < 3; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPuff)];
            BattleGetPartPosition(effect->target, g_BattleModels[effect->target].boneIndices[0], &child->pos);
            child->pos.vx += rand() % 1600 - 800;
            child->pos.vy += rand() % 1600 - 800;
            child->pos.vz += rand() % 1600 - 800;
            child->picture = rand() % 7;
            child->size = (rand() % 3) * 0x800 + 0x1000;
            angle = rand() % 4096;
            direction.vx = (rcos(angle) * 60) >> 12;
            direction.vy = (rsin(angle) * 60) >> 12;
            direction.vz = 0;
            rotation.vx = rotation.vz = 0;
            rotation.vy = rand() % 4096;
            RotMatrixYXZ(&rotation, &matrix);
            matrix.t[0] = matrix.t[1] = matrix.t[2] = 0;
            SetRotMatrix(&matrix);
            SetTransMatrix(&matrix);
            RotTransSV(&direction, &child->velocity, &flag);
        }
    }
    if (effect->frame == 40) {
        BattleFixedPointRampUpdateInit(0, 10);
    }
    if (++effect->frame == 50) {
        effect->startFrame = EFFECT_DONE;
    }
}
