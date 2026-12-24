//! PSYQ=3.3 CC1=2.6.3
#include "queig.h"

// BREAK_ALL is the larger rock of queig_draw_all.c.
#ifdef BREAK_ALL
#define DRAW_ROCK MagicDrawRockAll
#define BREAK_FRAME 26
#define PUFFS 4
#define PUFF_SIZE 0x800
#else
#define DRAW_ROCK MagicDrawRock
#define BREAK_FRAME 24
#define PUFFS 3
#define PUFF_SIZE 0x400
#endif

#define GROW_FRAMES 12
#define LAST_FRAME (BREAK_FRAME + 19)

void gteMIMefunc(SVECTOR* vertices, SVECTOR* change, long count, long amount);

// The rock rises in a cloud of dust, changes its shape and bursts at BREAK_FRAME.
void DRAW_ROCK(void) {
    MagicBreakEffect* effect = CURRENT_EFFECT;
    MagicBreakEffect* child;
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;
    s32 size;   // the registers show that the original also counts the targets with it and measures the dust
    s32 height; // and counts the puffs with this one
    s32 picture;

    size = (effect->radius << 12) / ROCK_RADIUS;
    if (effect->frame < GROW_FRAMES) {
        height = 0x10;
    } else if (effect->frame < 16) {
        height = size - size / 4 * (16 - effect->frame);
    } else {
        height = size;
    }
    if (effect->frame < BREAK_FRAME) {
        rotation.vx = rotation.vy = rotation.vz = 0;
        RotMatrix(&rotation, &matrix);
        matrix.t[0] = effect->pos.vx;
        matrix.t[1] = effect->pos.vy;
        matrix.t[2] = effect->pos.vz;
        scale.vx = size;
        scale.vy = height;
        scale.vz = size;
        ScaleMatrix(&matrix, &scale);
        CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
        SetRotMatrix(&matrix);
        SetTransMatrix(&matrix);
        SCRATCH_MODEL->model = g_MagicRockModel;
        SCRATCH_MODEL->flags = 0;
        SCRATCH_MODEL->uvOffset = 0;
        SCRATCH_MODEL->color = 0x80;
        SCRATCH_MODEL->tpage = 0;
        SCRATCH_MODEL->clut = 0;
        g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    } else {
        ROCK_WORK->model = g_MagicRockModel;
        ROCK_WORK->otLen = 12;
        ROCK_WORK->life = 3;
        ROCK_WORK->ot = g_cDb->ot;
        ROCK_WORK->prim = g_MagicPrimBuffer;
        ROCK_WORK->view = g_BattleWorldView.m;
        ROCK_WORK->scale.vx = ROCK_WORK->scale.vy = ROCK_WORK->scale.vz = size;
        ROCK_WORK->pos = effect->pos;
        g_MagicPrimBuffer = MagicAddShards(ROCK_WORK, effect->frame - BREAK_FRAME);
    }
    if (effect->frame >= LAST_FRAME) {
        effect->startFrame = EFFECT_DONE;
    }
    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == BREAK_FRAME) {
        for (size = 0; size < NUM_BATTLE_ACTOR; size++) {
            if ((1 << size) & g_MagicTargets) {
                BattleQueueTargetImpact(size);
            }
        }
    }
    if (effect->frame < GROW_FRAMES) {
        effect->radius += effect->growth;
        picture = rand() % 4;
#ifdef BREAK_ALL
        size = effect->radius >> 1;
#endif
        for (height = 0; height < PUFFS; height++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDust)];
#ifndef BREAK_ALL
            size = (s16)(effect->radius >> 1);
#endif
            child->pos.vx = effect->pos.vx + rand() % (size * 2) - size;
            child->pos.vy = effect->pos.vy - rand() % (size >> 3);
            child->pos.vz = effect->pos.vz + rand() % (size * 2) - size;
            child->radius = ((picture + height) & 3) << 5;
            child->growth = (rand() % 4) * 0x555 + PUFF_SIZE;
            child->height = child->radius + (s16)((effect->frame << 1) - 0x180);
            child->rise = rand() % 12 + 12 + effect->frame;
            child->radius += 0x80;
        }
    } else if (effect->frame >= 15 && effect->frame < 20) {
        MagicSetRockShape(g_MagicRockStart);
        gteMIMefunc((SVECTOR*)(g_MagicRockModel + 1), g_MagicRockChange, ROCK_VERTICES, effect->height);
        effect->height += effect->rise;
        if (effect->height > 0x1000) {
            effect->height = 0x1000;
        }
    }
    effect->frame++;
}
