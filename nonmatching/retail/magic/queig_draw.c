//! PSYQ=3.3 CC1=2.6.3
// queig 0x1cdc-0x2818. A readable sketch, not compared yet. Needs gteMIMefunc (0x8003a28c in USA), which no matched unit outside MAGIC calls.
#include "queig.h"

#define GROW_FRAMES 12

void gteMIMefunc(SVECTOR* vertices, SVECTOR* change, long count, long amount);

// The rock rises, changes its shape and bursts at BREAK_FRAME.
static void DrawRock(MagicBreakEffect* effect, s32 breakFrame, s32 size, s32 height) {
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;

    if (effect->frame < breakFrame) {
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
        EFFECT_DESC->model = g_MagicRockModel;
        EFFECT_DESC->flags = 0;
        EFFECT_DESC->uvOffset = 0;
        EFFECT_DESC->color = 0x80;
        EFFECT_DESC->tpage = 0;
        EFFECT_DESC->clut = 0;
        g_MagicPrimBuffer = BattleModelAddPrims(EFFECT_DESC, g_cDb->ot, 12, g_MagicPrimBuffer);
    } else {
        ROCK_WORK->model = g_MagicRockModel;
        ROCK_WORK->otLen = 12;
        ROCK_WORK->life = 3;
        ROCK_WORK->ot = g_cDb->ot;
        ROCK_WORK->prim = g_MagicPrimBuffer;
        ROCK_WORK->view = g_BattleWorldView.m;
        ROCK_WORK->scale.vx = ROCK_WORK->scale.vy = ROCK_WORK->scale.vz = size;
        ROCK_WORK->pos = effect->pos;
        g_MagicPrimBuffer = MagicAddRock(ROCK_WORK, effect->frame - breakFrame);
    }
}

static void UpdateRock(MagicBreakEffect* effect, s32 breakFrame, s32 puffs, s32 puffSize) {
    MagicBreakEffect* child;
    s32 picture;
    s32 radius;
    s32 i;

    if (effect->frame == breakFrame) {
        for (i = 0; i < ACTOR_COUNT; i++) {
            if ((1 << i) & g_MagicTargets) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (effect->frame < GROW_FRAMES) {
        effect->radius += effect->growth;
        picture = rand() % 4;
        for (i = 0; i < puffs; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDust)];
            radius = effect->radius >> 1;
            child->pos.vx = effect->pos.vx + rand() % (radius * 2) - radius;
            child->pos.vy = effect->pos.vy - rand() % (radius >> 3);
            child->pos.vz = effect->pos.vz + rand() % (radius * 2) - radius;
            child->radius = ((picture + i) & 3) << 5;
            child->growth = (rand() % 4) * 0x555 + puffSize;
            child->height = child->radius - 0x180 + (effect->frame << 1);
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

static s32 GetRockHeight(MagicBreakEffect* effect, s32 size) {
    if (effect->frame < 12) {
        return 0x10;
    }
    if (effect->frame < 16) {
        return size - size / 4 * (16 - effect->frame);
    }
    return size;
}

void MagicDrawRockAll(void) {
    MagicBreakEffect* effect = CURRENT_EFFECT;
    s32 size = (effect->radius << 12) / ROCK_RADIUS;

    DrawRock(effect, 26, size, GetRockHeight(effect, size));
    if (effect->frame >= 45) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        UpdateRock(effect, 26, 4, 0x800);
    }
}

void MagicDrawRock(void) {
    MagicBreakEffect* effect = CURRENT_EFFECT;
    s32 size = (effect->radius << 12) / ROCK_RADIUS;

    DrawRock(effect, 24, size, GetRockHeight(effect, size));
    if (effect->frame >= 43) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        UpdateRock(effect, 24, 3, 0x400);
    }
}
