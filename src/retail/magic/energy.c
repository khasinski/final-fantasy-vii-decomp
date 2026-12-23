//! PSYQ=3.3 CC1=2.6.3

#include "energy.h"

#ifndef ENERGY_SOUND
#define ENERGY_SOUND 0x164
#endif

// Fire the beam, then raise the whirl, the dome and the debris where it lands.
void MagicUpdateEnergy(void) {
    MagicEnergyEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicEnergyEffect* child;
    SVECTOR distance;
    SVECTOR unused[2]; // the original reserves this space
    s16 length;
    s16 i;

    if (!g_BattlePaused) {
        if (effect->frame == 0) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlash)];
            child->pos.vx = effect->pos.vx;
            child->pos.vy = effect->pos.vy;
            child->pos.vz = effect->pos.vz;
        }
        if (effect->frame == 0) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBeam)];
            child->pos.vx = effect->pos.vx;
            child->pos.vy = effect->pos.vy;
            child->pos.vz = effect->pos.vz;
            distance.vx = effect->velocity.vx - child->pos.vx;
            distance.vy = effect->velocity.vy - child->pos.vy;
            distance.vz = effect->velocity.vz - child->pos.vz;
            length = SquareRoot0(distance.vx * distance.vx + distance.vy * distance.vy +
                                 distance.vz * distance.vz);
            child->length = length * 0x1200 / 3000;
            child->unused1A = 0;
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBeamHead)];
            child->pos.vx = effect->pos.vx;
            child->pos.vy = effect->pos.vy;
            child->pos.vz = effect->pos.vz;
            child->length = length;
            child->unused1A = 0;
        }
        if (effect->frame >= 7 && effect->frame < 14) {
            for (i = 0; i < 2; i++) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawImpact)];
                child->pos.vx = effect->velocity.vx + rand() % 1200 - 600;
                child->pos.vy = effect->velocity.vy + rand() % 1200 - 600;
                child->pos.vz = effect->velocity.vz + rand() % 1200 - 600;
            }
        }
        if (effect->frame == 10) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawWhirl)];
            child->pos.vx = effect->velocity.vx;
            child->pos.vy = 0;
            child->pos.vz = effect->velocity.vz;
            child->shape = 0;
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBlast)];
            child->pos.vx = effect->velocity.vx;
            child->pos.vy = -300;
            child->pos.vz = effect->velocity.vz;
            for (i = 0; i < 20; i++) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDebris)];
                child->pos.vx = effect->velocity.vx;
                child->pos.vz = effect->velocity.vz;
                child->pos.vy = 0;
                MagicRandomOffset(-250, 100, &child->velocity);
                child->shape = rand() % 7;
            }
            BattlePlaySoundAtActor(ENERGY_SOUND, effect->target, 0x40);
        }
        if (effect->frame == 35) {
            BattleQueueTargetImpact(effect->target);
        }
        if (++effect->frame == 45) {
            effect->startFrame = EFFECT_DONE;
            BattleFixedPointRampUpdateInit(0, 10);
        }
    }
}

void MagicAttachTarget(s32 target, s32 caster) {
    MagicEnergyEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateEnergy)];
    SVECTOR direction;

    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[6], &effect->pos);
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->velocity);
    direction.vx = effect->velocity.vx - effect->pos.vx;
    direction.vy = effect->velocity.vy - effect->pos.vy;
    direction.vz = effect->velocity.vz - effect->pos.vz;
    BattleMatrixFromDirection(&direction, &g_MagicBeamBasis);
    effect->target = target;
    g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
    BattleFixedPointRampUpdateInit(0xC00, 10);
    BattlePlaySoundAtActor(0xFA, caster, 0x40);
}
