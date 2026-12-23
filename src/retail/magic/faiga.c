//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

// A ball of fire flickers over the targets while flames gather around it, then three rings of
// fire spread out one inside the other.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 angle;
    s16 phase;
    s16 spin; // of a ring. Of the ball: how far it leans
    s16 size;
    s16 growth;
    s16 step; // of the flames' growth. Of the ball: its full size
    s16 pad18[4];
} MagicFireEffect;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define FIRE_MODEL ((ModelRenderDesc*)0x1F800000)

extern MagicFireEffect g_BattleEffectSlots[];
extern s32 g_MagicInnerModel[];
extern s32 g_MagicRingModel[];
extern SpriteRenderDesc g_MagicBall;
extern SpriteRenderDesc g_MagicFlame;
extern s32 g_MagicTargets;
extern s32* g_MagicPageTask;
extern u_long g_MagicTexture[];

void MagicSelectPage(void);

void MagicDrawInnerRing(void) {
    MagicFireEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;
    ModelRenderDesc* model;
    s16 level;

    rotation.vx = 0;
    rotation.vy = effect->angle + effect->phase;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->size;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    level = 0x80;
    model = FIRE_MODEL;
    model->model = g_MagicInnerModel;
    FIRE_MODEL->flags = 8;
    FIRE_MODEL->uvOffset = 0;
    FIRE_MODEL->color = level;
    FIRE_MODEL->tpage = 0x20;
    FIRE_MODEL->clut = 0;
    if (effect->frame < 13) {
        FIRE_MODEL->color = level - (13 - effect->frame) * 9;
    } else if (effect->frame >= 20) {
        FIRE_MODEL->color = level - (effect->frame - 20) * 14;
    }
    g_MagicPrimBuffer = BattleModelAddPrims(model, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 29) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->size += effect->growth;
        if (effect->size < 0) {
            effect->size = 0x7000;
        }
        effect->angle += effect->spin;
        effect->frame++;
    }
}

void MagicDrawMiddleRing(void) {
    MagicFireEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;
    ModelRenderDesc* model;
    s16 level;

    rotation.vx = 0;
    rotation.vy = effect->angle + effect->phase;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->size;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    level = 0x80;
    model = FIRE_MODEL;
    model->model = g_MagicRingModel;
    FIRE_MODEL->flags = 8;
    FIRE_MODEL->uvOffset = 0;
    FIRE_MODEL->color = level;
    FIRE_MODEL->tpage = 0x20;
    FIRE_MODEL->clut = 0;
    if (effect->frame < 13) {
        FIRE_MODEL->color = level - (13 - effect->frame) * 9;
    } else if (effect->frame >= 22) {
        FIRE_MODEL->color = level - (effect->frame - 22) * 9;
    }
    g_MagicPrimBuffer = BattleModelAddPrims(model, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 35) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->size += effect->growth;
        if (effect->size < 0) {
            effect->size = 0x7000;
        }
        effect->angle += effect->spin;
        effect->frame++;
    }
}

void MagicDrawOuterRing(void) {
    MagicFireEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;
    ModelRenderDesc* model;
    s16 level;

    rotation.vx = 0;
    rotation.vy = effect->angle + effect->phase;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->size;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    level = 0x80;
    model = FIRE_MODEL;
    model->model = g_MagicRingModel;
    FIRE_MODEL->flags = 8;
    FIRE_MODEL->uvOffset = 0;
    FIRE_MODEL->color = level;
    FIRE_MODEL->tpage = 0x20;
    FIRE_MODEL->clut = 0;
    if (effect->frame < 13) {
        FIRE_MODEL->color = level - (13 - effect->frame) * 9;
    } else if (effect->frame >= 23) {
        FIRE_MODEL->color = level - (effect->frame - 23) * 9;
    }
    g_MagicPrimBuffer = BattleModelAddPrims(model, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 36) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->size += effect->growth;
        if (effect->size < 0) {
            effect->size = 0x7000;
        }
        effect->angle += effect->spin;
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
    if (effect->frame == 8) {
        size = effect->size << 12;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawInnerRing)];
        child->angle = 0;
        child->phase = 0;
        child->spin = -20;
        child->pos = effect->pos;
        child->size = (size / 750) >> 1;
        child->growth = size / 24000;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawMiddleRing)];
        child->angle = 0;
        child->phase = -0x400;
        child->spin = -34;
        child->pos = effect->pos;
        child->size = (size / 620) >> 1;
        child->growth = size / 19840;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawOuterRing)];
        child->angle = 0;
        child->phase = -0x400;
        child->spin = -26;
        child->pos = effect->pos;
        child->size = (size / 600) >> 1;
        child->growth = size / 19200;
    }
    if (effect->frame < 8) {
        g_BattleStageFarColor.r = 0x20;
        g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
        level = effect->frame * 448;
    } else if (effect->frame >= 38) {
        level = 0xE00 - (effect->frame - 38) * 597;
        if (level < 0) {
            level = 0;
        }
    } else {
        level = 0xE00;
    }
    if (effect->frame == 29) {
        for (i = 0; i < 10; i++) {
            if ((1 << i) & g_MagicTargets) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (effect->frame >= 46) {
        level = 0;
        g_BattleStageFarColor.r = 0;
        effect->startFrame = EFFECT_DONE;
    }
    SET_STAGE_FADE(level);
    effect->frame++;
}

void MagicDrawBall(void) {
    MagicFireEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, effect->size, -effect->spin);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicBall, g_cDb->ot, 12, g_MagicPrimBuffer);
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

void MagicDrawFlame(void) {
    MagicFireEffect* effect = CURRENT_EFFECT;

    g_MagicFlame.frameIndex = effect->frame;
    BattleSetBillboardMatrix(&effect->pos, effect->size, -(effect->size >> 2));
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicFlame, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 7) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicUpdateFlames(void) {
    MagicFireEffect* effect = CURRENT_EFFECT;
    MagicFireEffect* child;
    s32 random;
    s32 size;
    s32 radius;
    s32 scale;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame >= 3 && effect->frame < 37) {
        radius = effect->size;
        scale = (radius << 12) / 650;
        radius += radius >> 1;
        for (i = 0; i < 3; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlame)];
            child->pos = effect->pos;
            child->pos.vx += rand() % (radius * 2) - radius;
            child->pos.vy += rand() % (radius * 2) - radius;
            child->pos.vz += rand() % (radius * 2) - radius;
            size = effect->growth + (random = rand() % 0x1000 + 0x800);
            child->size = (size * scale) >> 12;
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
    s32 radius;
    s32 target;
    s32 count;
    s32 i;

    for (i = 0, count = 0; i < 10; i++) {
        if ((1 << i) & g_MagicTargets) {
            if (++count == 1) {
                target = i;
            }
        }
    }
    g_BattleEffectSlots[g_BattleEffectCursor].startFrame = EFFECT_DONE;
    slots = g_BattleEffectSlots;
    effect = &slots[BattleEffectRegister(MagicDrawBall)];
    if (count == 1) {
        BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->pos);
        radius = g_BattleModels[target].collisionRadius + 0x100;
        if (radius > 1900) {
            radius = 1900;
        }
    } else {
        BattleEntityGetCenter(g_MagicTargets, &effect->pos);
        effect->pos.vy = -0x500;
        radius = 0x600;
    }
    effect->size = 0x5555;
    effect->growth = 0xAAA;
    effect->spin = radius >> 1;
    effect->step = effect->size;
    child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateFire)];
    child->pos = effect->pos;
    child->size = radius;
    child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateFlames)];
    child->pos = effect->pos;
    child->size = radius;
    child->growth = 0;
    child->step = 0x80;
}

void MagicStart(s32 targets, s32 caster) {
    g_MagicPageTask = (s32*)&g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicStartFire);
    g_MagicTargets = targets;
    BattleAkaoCommand(0x20, BattleEntityGetStereoPan(targets), 0x8E);
}
