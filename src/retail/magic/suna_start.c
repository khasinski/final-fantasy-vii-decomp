//! PSYQ=3.3 CC1=2.6.3
#include "suna.h"

extern s16 g_MagicTargets;
extern u_long g_MagicTexture[];
extern u_long g_MagicPuffTexture[];

void MagicUpdatePollen(void);
void MagicDrawCone(void);
void MagicDrawSequence(void);

// Blows a cone of pollen over the targets, then puffs rise from them.
void MagicUpdateAttack(void) {
    MagicPollenEffect* effect = CURRENT_EFFECT;
    MagicPollenEffect* child;
    SVECTOR distance;
    s16 angle;
    s16 i;
    s16 j;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        angle = ratan2(effect->velocity.vx - effect->pos.vx, effect->velocity.vz - effect->pos.vz);
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdatePollen)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        child->velocity.vx = (effect->velocity.vx - effect->pos.vx) / 20;
        child->velocity.vy = 0;
        child->velocity.vz = (effect->velocity.vz - effect->pos.vz) / 20;
        child->angle = angle;
        child->speed = 0;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawCone)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        child->velocity.vz = 0x400;
        child->velocity.vy = angle - 0x400;
        distance.vx = effect->velocity.vx - effect->pos.vx;
        distance.vz = effect->velocity.vz - effect->pos.vz;
        child->scale =
            (s16)SquareRoot0(distance.vx * distance.vx + distance.vz * distance.vz) * 0x1500 / 2800;
        child->speed = 0;
    }
    if (effect->frame == 35) {
        for (i = 0; i < TARGET_COUNT; i++) {
            if ((g_MagicTargets >> i) & 1) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (effect->frame >= 32 && effect->frame < 39) {
        for (i = 0; i < TARGET_COUNT; i++) {
            if ((g_MagicTargets >> i) & 1) {
                for (j = 0; j < 2; j++) {
                    child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSequence)];
                    BattleGetPartPosition(i, g_BattleModels[i].boneIndices[0], &child->pos);
                    child->pos.vx += rand() % 1000 - 500;
                    child->pos.vy += rand() % 1000 - 500;
                    child->pos.vz += rand() % 1000 - 500;
                    child->kind = rand() & 3;
                }
            }
        }
    }
    if (++effect->frame == 50) {
        effect->startFrame = EFFECT_DONE;
    }
}

// Never called.
void MagicUnused(void) {
}

void MagicStart(s32 targets, s32 caster) {
    MagicPollenEffect* effect;
    s16 i;

    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleSetLoadTimToVram(g_MagicPuffTexture, 0, 0, 0);
    for (i = 0; i < SPARK_COUNT; i++) {
        g_MagicSparks[i].active = 0;
    }
    g_MagicTargets = targets;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateAttack)];
    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[8], &effect->pos);
    BattleEntityGetCenter(targets, &effect->velocity);
    BattlePlaySoundAtActor(0x69, caster, 0x40);
}
