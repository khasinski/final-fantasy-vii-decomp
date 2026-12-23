//! PSYQ=3.3 CC1=2.6.3

#include "heat.h"

extern VECTOR g_MagicSwirlScale;
extern ModelRenderDesc g_MagicSwirl;
extern s32* g_MagicSwirlModels[];
extern SpriteRenderDesc g_MagicSpark;
extern ModelRenderDesc g_MagicWave;
extern SpriteRenderDesc g_MagicWaveGlow;

// The blue version keeps the scale of the wave in a variable and draws the glow into the other buffer.
#ifdef HEAT_GLOBAL_SCALE
extern VECTOR g_MagicWaveScale;
#define WAVE_SCALE g_MagicWaveScale
#define WAVE_GLOW_BUFFER g_BattlePrim
#else
#define WAVE_SCALE scale
#define WAVE_GLOW_BUFFER g_MagicPrimBuffer
#endif

#define FLAME_FRAMES 15
#define WAVE_FRAMES 20
#define WAVE_SPEED 240

// A twisted flame that turns while it rises.
void MagicDrawSwirl(void) {
    MATRIX world;
    MATRIX view;
    SVECTOR rotation;
    MagicHeatEffect* effect = CURRENT_EFFECT;

    rotation.vx = rotation.vy = 0;
    rotation.vz = effect->angle;
    RotMatrix(&rotation, &world);
#ifdef HEAT_GLOBAL_SCALE
    g_MagicSwirlScale.vx = g_MagicSwirlScale.vy = g_MagicSwirlScale.vz = 0x1000;
#endif
    ScaleMatrix(&world, &g_MagicSwirlScale);
    world.t[0] = effect->pos.vx;
    world.t[1] = effect->pos.vy;
    world.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &world, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicSwirl.color = 0x80 - effect->frame * 8;
    g_MagicSwirl.model = g_MagicSwirlModels[effect->shape];
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicSwirl, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vy -= 100;
        effect->angle += 0x100;
        if (++effect->frame == FLAME_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawSpark(void) {
    MagicHeatEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x2000, 0);
    g_MagicSpark.frameIndex = effect->shape;
    g_MagicSpark.color.r = g_MagicSpark.color.g = g_MagicSpark.color.b = 0x80 - effect->frame * 8;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSpark, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vy -= 300;
        if (++effect->frame == FLAME_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// The wave that runs out over the ground. Sparks and flames rise along its edge.
void MagicDrawWave(void) {
#ifndef HEAT_GLOBAL_SCALE
    VECTOR scale;
#endif
    SVECTOR rotation;
    MATRIX view;
    MATRIX world;
    MagicHeatEffect* effect = CURRENT_EFFECT;
    MagicHeatEffect* child;
    s16 sparkRadius;
    s16 radius;
    s16 angle;
    s16 i;

    rotation.vx = 0;
    rotation.vy = effect->frame << 6;
    rotation.vz = 0;
    RotMatrixYXZ(&rotation, &world);
    WAVE_SCALE.vx = WAVE_SCALE.vy = WAVE_SCALE.vz = effect->frame * 2000;
    ScaleMatrix(&world, &WAVE_SCALE);
    world.t[0] = effect->pos.vx;
    world.t[1] = effect->pos.vy;
    world.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &world, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicWave.color = 0x80 - effect->frame * 6;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicWave, g_cDb->ot, 12, g_MagicPrimBuffer);

    rotation.vz = rotation.vy = 0;
    rotation.vx = 0x400;
    RotMatrix(&rotation, &world);
    WAVE_SCALE.vx = WAVE_SCALE.vy = WAVE_SCALE.vz = effect->frame * 800;
    ScaleMatrix(&world, &WAVE_SCALE);
    world.t[0] = effect->pos.vx;
    world.t[1] = 0;
    world.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &world, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicWaveGlow.color.r = g_MagicWaveGlow.color.g = g_MagicWaveGlow.color.b = 0x80 - effect->frame * 6;
    WAVE_GLOW_BUFFER = BattleSpriteAnimAdd(&g_MagicWaveGlow, g_cDb->ot, 12, WAVE_GLOW_BUFFER);
    if (!g_BattlePaused) {
        sparkRadius = effect->frame * WAVE_SPEED;
        radius = effect->frame * WAVE_SPEED;
#ifdef HEAT_GLOBAL_SCALE
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpark)];
#endif
        for (i = 0; i < 2; i++) {
#ifndef HEAT_GLOBAL_SCALE
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpark)];
#endif
            angle = rand() % 4096;
            child->pos.vx = (rcos(angle) * sparkRadius) >> 12;
            child->pos.vz = (rsin(angle) * sparkRadius) >> 12;
            child->pos.vy = 0;
            child->shape = rand() % 16;
        }
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSwirl)];
        angle = rand() % 4096;
        child->pos.vx = (rcos(angle) * radius) >> 12;
        child->pos.vz = (rsin(angle) * radius) >> 12;
        child->pos.vy = 0;
        child->shape = rand() % 4;
        child->angle = rand() % 4096;
        for (i = 0; i < 4; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawImpact)];
            angle = rand() % 4096;
            child->pos.vx = (rcos(angle) * radius) >> 12;
            child->pos.vz = (rsin(angle) * radius) >> 12;
            child->pos.vy = 0;
        }
        if (++effect->frame == WAVE_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
