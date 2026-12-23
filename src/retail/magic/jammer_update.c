//! PSYQ=3.3 CC1=2.6.3
#include "jammer.h"



// Chips fly to the target in a spread stream, then puffs burst out of it.
void MagicUpdateAttack(void) {
    MagicJammerEffect* effect = CURRENT_EFFECT;
    MagicJammerEffect* child;
    SVECTOR spread;
    SVECTOR rotation;
    MATRIX matrix;
    s32 flag;
    s16 angle;
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame < 20) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawChip)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        child->velocity.vx = (effect->velocity.vx - effect->pos.vx) / 15;
        child->velocity.vy = (effect->velocity.vy - effect->pos.vy) / 15;
        child->velocity.vz = (effect->velocity.vz - effect->pos.vz) / 15;
        angle = rand() % 4096;
        spread.vx = (rcos(angle) * 60) >> 12;
        spread.vy = (rsin(angle) * 60) >> 12;
        spread.vz = 0;
        rotation.vx = rotation.vz = 0;
        rotation.vy = child->yaw =
            ratan2(effect->velocity.vx - effect->pos.vx, effect->velocity.vz - effect->pos.vz);
        RotMatrixYXZ(&rotation, &matrix);
        matrix.t[0] = child->velocity.vx;
        matrix.t[1] = child->velocity.vy;
        matrix.t[2] = child->velocity.vz;
        SetRotMatrix(&matrix);
        SetTransMatrix(&matrix);
        RotTransSV(&spread, &child->velocity, &flag);
        child->kind = rand() % CHIP_KINDS;
    }
    if (effect->frame == 24) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPulse)];
        child->pos.vx = effect->velocity.vx;
        child->pos.vy = effect->velocity.vy;
        child->pos.vz = effect->velocity.vz;
        BattlePlaySoundAtActor(0x189, effect->target, 0);
    }
    if (effect->frame >= 25 && effect->frame < 36) {
        for (i = 0; i < 2; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPuff)];
            BattleGetPartPosition(effect->target, g_BattleModels[effect->target].boneIndices[0], &child->pos);
            child->pos.vx += rand() % (PUFF_SPREAD * 2) - PUFF_SPREAD;
            child->pos.vy += rand() % (PUFF_SPREAD * 2) - PUFF_SPREAD;
            child->pos.vz += rand() % (PUFF_SPREAD * 2) - PUFF_SPREAD;
            child->kind = rand() % PUFF_KINDS;
            child->scale = rand() % 3 * 2048 + 4096;
            angle = rand() % 4096;
            spread.vx = (rcos(angle) * 60) >> 12;
            spread.vy = (rsin(angle) * 60) >> 12;
            spread.vz = 0;
            rotation.vx = rotation.vz = 0;
            rotation.vy = rand() % 4096;
            RotMatrixYXZ(&rotation, &matrix);
            matrix.t[0] = matrix.t[1] = matrix.t[2] = 0;
            SetRotMatrix(&matrix);
            SetTransMatrix(&matrix);
            RotTransSV(&spread, &child->velocity, &flag);
        }
    }
    if (effect->frame == 30) {
        BattleQueueTargetImpact(effect->target);
    }
    if (++effect->frame == 50) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicAttachTarget(s32 target, s32 caster) {
    MagicJammerEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateAttack)];

    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[9], &effect->pos);
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->velocity);
    effect->target = target;
    effect->caster = caster;
    BattlePlaySoundAtActor(0x11E, caster, 0);
}
