//! PSYQ=3.3 CC1=2.6.3
#include "napalm.h"

#define WAVE_FRAMES 30

extern s16 g_MagicWaveLevel;
extern ModelRenderDesc g_MagicWave;
extern s32 g_MagicWaveOuterModel[];
extern s32 g_MagicWaveInnerModel[];
extern SVECTOR g_MagicWaveFrom[];
extern SVECTOR g_MagicWaveTo[];

#ifndef WAVE_BODY_FLAGS
#define WAVE_BODY_FLAGS (MODEL_NO_CULL | MODEL_SEMI_TRANS) // rocket has a solid one
#endif

// The wave of fire on the ground: it grows from one shape to another and turns.
void MagicDrawWave(void) {
    MATRIX world;
    MATRIX view;
    SVECTOR angles;
    SVECTOR tail; // unused, like the two below: left over, MagicDrawMissile in missile_draw.c has them for its smoke
    SVECTOR puff;
    SVECTOR step;
    VECTOR scale;
    MagicNapalmEffect* effect = CURRENT_EFFECT;
    MagicNapalmEffect* dust;
    SVECTOR* from;
    SVECTOR* to;
    SVECTOR* vertices;
    SVECTOR* a;
    SVECTOR* b;
    SVECTOR* vertex;
    s16 count;
    s16 radius;
    s16 angle;
    s16 i;

    angles.vy = effect->frame * 0x20;
    angles.vx = angles.vz = 0;
    RotMatrix(&angles, &world);
    scale.vx = scale.vy = scale.vz = effect->frame * 400 + 0x1000;
    ScaleMatrix(&world, &scale);
    world.t[0] = effect->pos.vx;
    world.t[1] = effect->pos.vy;
    world.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &world, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicWave.flags = WAVE_BODY_FLAGS;
    g_MagicWave.model = g_MagicWaveModel;
    g_MagicWave.color = g_MagicWaveLevel << 4;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicWave, g_cDb->ot, 12, g_MagicPrimBuffer);
    g_MagicWave.flags = MODEL_NO_CULL | MODEL_SEMI_TRANS;
    g_MagicWave.model = g_MagicWaveInnerModel;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicWave, g_cDb->ot, 12, g_MagicPrimBuffer);
    g_MagicWave.flags = MODEL_DEPTH_CUE | MODEL_NO_CULL | MODEL_SEMI_TRANS;
    g_MagicWave.model = g_MagicWaveOuterModel;
    g_MagicWave.color = 0x1000 - g_MagicWaveLevel * 0x200;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicWave, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        from = g_MagicWaveFrom;
        to = g_MagicWaveTo;
        vertices = (SVECTOR*)(g_MagicWaveModel + 1);
        count = g_MagicWaveModel[0];
        count /= 8;
        for (i = 0; i < count; i++) {
            a = &from[i];
            b = &to[i];
            vertex = &vertices[i];
            vertex->vx = a->vx + (b->vx - a->vx) * effect->frame / WAVE_FRAMES;
            vertex->vy = a->vy + (b->vy - a->vy) * effect->frame / WAVE_FRAMES;
            vertex->vz = a->vz + (b->vz - a->vz) * effect->frame / WAVE_FRAMES;
        }
        if (effect->frame < 22) {
            radius = effect->frame * 80;
            for (i = 0; i < 4; i++) {
                angle = rand() % 0x1000;
                dust = &g_BattleDetachedSlots[BattleDetachedRegister(MagicDrawDust)];
                dust->pos.vx = effect->pos.vx + (rcos(angle) * radius >> 12);
                dust->pos.vz = effect->pos.vz + (rsin(angle) * radius >> 12);
                dust->pos.vy = -150;
                dust->type = PUFF_DUST;
            }
        }
        g_BattleCameraTarget.vy += (s16)(effect->frame % 2) * 16 - 8;
        if (effect->frame >= WAVE_FRAMES - 7) {
            g_MagicWaveLevel--;
        }
        effect->frame++;
        if (effect->frame == WAVE_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
