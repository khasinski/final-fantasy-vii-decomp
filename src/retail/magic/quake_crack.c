//! PSYQ=3.3 CC1=2.6.3

#include "quake.h"

extern SVECTOR g_MagicSpikeRotation;
extern ModelRenderDesc g_MagicSpike;

// A spike of rock that points along the path. The later ones are larger.
void MagicDrawSpike(void) {
    MagicQuakeEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MATRIX direction;
    MATRIX world;
    MATRIX view;
    SVECTOR forward;
    VECTOR scale;

    forward.vx = effect->velocity.vx - g_MagicPathStart.vx;
    forward.vy = 0;
    forward.vz = effect->velocity.vz - g_MagicPathStart.vz;
    BattleMatrixFromDirection(&forward, &direction);
    RotMatrixYXZ(&g_MagicSpikeRotation, &world);
    MulMatrix0(&direction, &world, &world);
    scale.vx = scale.vy = scale.vz = effect->shape * 0x180 + 0xE00;
    ScaleMatrix(&world, &scale);
    world.t[0] = effect->velocity.vx;
    world.t[1] = 0;
    world.t[2] = effect->velocity.vz;
    CompMatrix(&g_BattleWorldView.m, &world, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicSpike.color = 96 - effect->frame * 24;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicSpike, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == 4) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Leave a spike, a stone and some dust, and step towards the target.
void MagicUpdateCrack(void) {
    MagicQuakeEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicQuakeEffect* child;
    s16 angle;

    if (!g_BattlePaused) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpike)];
        child->velocity.vx = effect->pos.vx;
        child->velocity.vz = effect->pos.vz;
        child->velocity.vy = 0;
        child->shape = effect->frame;
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vz += effect->velocity.vz;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDebris)];
        child->pos.vx = effect->pos.vx;
        child->pos.vz = effect->pos.vz;
        child->pos.vy = 0;
        angle = rand() % 4096;
        child->velocity.vx = (rcos(angle) * 100) >> 12;
        child->velocity.vz = (rsin(angle) * 100) >> 12;
        child->velocity.vy = -rand() % 200 - 100;
        child->shape = rand() % 16 + 4;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawImpactExact)];
        child->pos.vx = effect->pos.vx + rand() % 600 - 300;
        child->pos.vz = effect->pos.vz + rand() % 600 - 300;
        child->pos.vy = 0;
        if (++effect->frame == 12) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
