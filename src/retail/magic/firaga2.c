//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"
#include "model_cue.h"

// A ball of fire shrinks above the targets, drawing in sparks, and bursts into a dome and a ring.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 padC[2];
    s16 pad10;
    s16 size;
    s16 growth;
    s16 step; // of the sparks' growth. Of the ball: its full size
    s16 pad18[4];
} MagicFireEffect;

#define FIRE_MODEL ((ModelRenderDesc*)0x1F800000)

extern MagicFireEffect g_BattleEffectSlots[];
extern s32 g_MagicDomeModel[];
extern s32 g_MagicBallModel[];
extern s32 g_MagicRingModel[];
extern s32 g_MagicTargets;
extern s32* g_MagicPageTask;
extern u_long g_MagicTexture[];

void MagicSelectPage(void);

void MagicDrawDome(void) {
    MagicFireEffect* effect = CURRENT_EFFECT;
    SVECTOR unused; // the original reserves this space
    MATRIX unused2; // the original reserves this space
    VECTOR unused3; // the original reserves this space
    s32 depth;

    BattleSetBillboardMatrix(&effect->pos, effect->size, 0);
    depth = 0;
    if (effect->frame >= 12) {
        depth = (effect->frame - 12) * 0x155;
    }
    MODEL_CUE_WORK->model = g_MagicDomeModel;
    MODEL_CUE_WORK->otLen = 12;
    MODEL_CUE_WORK->ot = g_cDb->ot;
    MODEL_CUE_WORK->prim = g_MagicPrimBuffer;
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = MagicAddCuedModel(MODEL_CUE_WORK, depth);
    if (effect->frame >= 24) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->size += effect->growth;
        effect->growth -= effect->growth >> 3;
        effect->frame++;
    }
}

void MagicDrawRing(void) {
    MagicFireEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;
    ModelRenderDesc* model;

    rotation.vx = -0x400;
    rotation.vy = 0;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = 0;
    matrix.t[2] = effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->size;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    model = FIRE_MODEL;
    model->model = g_MagicRingModel;
    FIRE_MODEL->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
    FIRE_MODEL->uvOffset = 0;
    FIRE_MODEL->tpage = 0;
    FIRE_MODEL->clut = 0;
    if (effect->frame < 6) {
        FIRE_MODEL->color = 0x1000 - effect->frame * 597;
    } else if (effect->frame >= 12) {
        FIRE_MODEL->color = (effect->frame - 12) * 298;
    } else {
        FIRE_MODEL->color = 0x200;
    }
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(model, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 24) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->size += effect->growth;
        effect->frame++;
    }
}

void MagicUpdateFire(void) {
    MagicFireEffect* effect;
    MagicFireEffect* child;
    s16 level;
    s32 size;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    if (effect->frame == 32) {
        size = effect->size << 12;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDome)];
        child->pos = effect->pos;
        child->size = 0;
        child->growth = size / 2600;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRing)];
        child->pos = effect->pos;
        child->size = 0;
        child->growth = size / 2900;
    }
    if (effect->frame < 8) {
        g_BattleStageFarColor.r = 0x20;
        g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
        level = effect->frame * 448;
    } else if (effect->frame >= 58) {
        level = 0xE00 - (effect->frame - 58) * 597;
        if (level < 0) {
            level = 0;
        }
    } else {
        level = 0xE00;
    }
    if (effect->frame == 57) {
        for (i = 0; i < 10; i++) {
            if ((1 << i) & g_MagicTargets) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (effect->frame >= 66) {
        level = 0;
        g_BattleStageFarColor.r = 0;
        effect->startFrame = EFFECT_DONE;
    }
    SET_STAGE_FADE(level);
    effect->frame++;
}

void MagicDrawBall(void) {
    MagicFireEffect* effect = CURRENT_EFFECT;
    SVECTOR unused; // the original reserves this space
    MATRIX unused2; // the original reserves this space
    VECTOR unused3; // the original reserves this space

    BattleSetBillboardMatrix(&effect->pos, effect->size, -(effect->size >> 3));
    FIRE_MODEL->model = g_MagicBallModel;
    FIRE_MODEL->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
    FIRE_MODEL->uvOffset = 0;
    FIRE_MODEL->color = 0;
    FIRE_MODEL->tpage = 0;
    FIRE_MODEL->clut = 0;
    g_MagicPrimBuffer = BattleModelAddPrims(FIRE_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 12) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        switch (effect->frame) {
        case 2:
        case 6:
            BattleFixedPointRampInit(1);
            effect->size -= effect->growth;
            break;
        case 3:
            BattleFixedPointRampReconfigure(2);
            effect->size -= effect->growth;
            break;
        case 4:
            effect->size = effect->step;
            break;
        case 7:
            BattleFixedPointRampReconfigure(4);
            effect->size -= effect->growth;
            break;
        case 0:
        case 1:
        case 5:
        case 8:
        case 9:
        case 10:
        case 11:
            effect->size -= effect->growth;
            break;
        }
        effect->frame++;
    }
}

void MagicDrawSpark(void) {
    MagicFireEffect* effect = CURRENT_EFFECT;
    SVECTOR unused; // the original reserves this space
    MATRIX unused2; // the original reserves this space
    VECTOR unused3; // the original reserves this space

    BattleSetBillboardMatrix(&effect->pos, effect->size, -(effect->size >> 3));
    FIRE_MODEL->model = g_MagicBallModel;
    FIRE_MODEL->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
    FIRE_MODEL->uvOffset = 0;
    FIRE_MODEL->color = 0;
    FIRE_MODEL->tpage = 0;
    FIRE_MODEL->clut = 0;
    FIRE_MODEL->color = effect->frame * 682;
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(FIRE_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 5) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->size -= effect->growth;
        effect->frame++;
    }
}

void MagicUpdateSparks(void) {
    MagicFireEffect* effect = CURRENT_EFFECT;
    MagicFireEffect* child;
    s32 size;
    s32 radius;
    s32 scale;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame >= 3 && effect->frame < 35) {
        radius = effect->size;
        scale = (radius << 12) / 2000;
        radius += radius >> 1;
        for (i = 0; i < 3; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpark)];
            child->pos = effect->pos;
            child->pos.vx += rand() % (radius * 2) - radius;
            child->pos.vy += rand() % (radius * 2) - radius;
            child->pos.vz += rand() % (radius * 2) - radius;
            size = effect->growth + 0x800 + rand() % 0x1000;
            child->size = (size * scale) >> 12;
            child->growth = child->size / 6;
        }
        effect->growth += effect->step;
    }
    if (effect->frame >= 46) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicStartFire(void) {
    MagicFireEffect* effect;
    MagicFireEffect* child;
    MagicFireEffect* slots;
    s32 target; // left over from the start of faiga, which has a special case for a single target
    s32 count;
    s32 i;

    for (i = 0, count = 0; i < 10; i++) {
        if ((1 << i) & g_MagicTargets) {
            if (count++ == 0) {
                target = i;
            }
        }
    }
    g_BattleEffectSlots[g_BattleEffectCursor].startFrame = EFFECT_DONE;
    slots = g_BattleEffectSlots;
    effect = &slots[BattleEffectRegister(MagicDrawBall)];
    BattleEntityGetCenter(g_MagicTargets, &effect->pos);
    effect->pos.vy = -0x700;
    effect->size = 0x2ABD;
    effect->growth = 0x557;
    effect->pad10 = 0x300;
    effect->step = effect->size;
    child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateFire)];
    child->pos = effect->pos;
    child->size = 0x600;
    child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateSparks)];
    child->pos = effect->pos;
    child->size = 0x600;
    child->growth = 0;
    child->step = 0x80;
}

void MagicStart(s32 targets, s32 caster) {
    g_MagicPageTask = (s32*)&g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicStartFire);
    g_MagicTargets = targets;
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targets), 0xA9);
}
