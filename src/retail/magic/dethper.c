//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"
#include "dethper.h"

// A model with a light and four smaller ones around it, always on the camera's side of the target.
// At the end it breaks into its faces.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 angle;
    s16 spin;
    s16 distance;
    s16 height;
    s16 size;
    s16 climb;
    s16 frames;
    s16 index; // of the target or, for the corners, their number
    s16 emblem;
    s16 pad1E;
} MagicEmblemEffect;

#define EFFECT_MODEL ((ModelRenderDesc*)0x1F800000)
#define CORNER_COUNT 4

extern MagicEmblemEffect g_BattleEffectSlots[];
extern s32 g_MagicEmblemModel[];
extern s32 g_MagicLightModel[];
extern s32 g_MagicCornerModel[];
extern VECTOR g_MagicEmblemFront;
extern VECTOR g_MagicLightFront;
extern VECTOR g_MagicCornerFront;
extern s16 g_MagicCornerFrames[CORNER_COUNT];
extern s32 g_MagicEmblemCount;
extern s32* g_MagicPageTask;
extern u_long g_MagicTexture[];
extern SVECTOR g_BattleCameraPos;

s32 MagicGetRotationAxis(VECTOR* from, VECTOR* to, VECTOR* axis);
void MagicRotateAboutAxis(s32 angle, MATRIX* matrix, VECTOR* axis);
void MagicSelectPage(void);

void MagicDrawEmblem(void) {
    MagicEmblemEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    SVECTOR offset;
    MATRIX matrix;
    MATRIX facing;
    VECTOR scale;
    VECTOR direction;
    VECTOR normal;
    VECTOR axis;
    s32 level;

    rotation.vx = 0;
    rotation.vy = effect->angle;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    offset.vx = 0;
    offset.vy = 0;
    offset.vz = -effect->distance;
    direction.vx = g_BattleCameraPos.vx - effect->pos.vx;
    direction.vy = 0;
    direction.vz = g_BattleCameraPos.vz - effect->pos.vz;
    VectorNormal(&direction, &normal);
    MagicRotateAboutAxis(MagicGetRotationAxis(&g_MagicEmblemFront, &normal, &axis), &facing, &axis);
    MulMatrix0(&facing, &matrix, &matrix);
    ApplyMatrix(&facing, &offset, (VECTOR*)matrix.t);
    matrix.t[0] += effect->pos.vx;
    matrix.t[1] += effect->pos.vy;
    matrix.t[2] += effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->size;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    if (effect->frame <= 32) {
        EFFECT_MODEL->model = g_MagicEmblemModel;
        EFFECT_MODEL->flags = MODEL_SEMI_TRANS;
        EFFECT_MODEL->uvOffset = 0;
        EFFECT_MODEL->color = level = 0x80;
        EFFECT_MODEL->tpage = 0x20;
        EFFECT_MODEL->clut = 0;
        if (effect->frame < 8) {
            EFFECT_MODEL->color = level - (8 - effect->frame) * 16;
        }
        g_MagicPrimBuffer = BattleModelAddPrims(EFFECT_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    } else {
        SHATTER_WORK->model = g_MagicEmblemModel;
        SHATTER_WORK->otLen = 12;
        SHATTER_WORK->ot = g_cDb->ot;
        SHATTER_WORK->prim = g_MagicPrimBuffer;
        SHATTER_WORK->emblem = effect->emblem;
        g_MagicPrimBuffer = MagicAddBrokenModel(SHATTER_WORK, effect->frame - 33);
    }
    if (effect->frame >= 53) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame == 44) {
            BattleQueueTargetImpact(effect->index);
        }
        if (effect->frame == 31) {
            BattleFixedPointRampInit(1);
        }
        if (effect->frame == 32) {
            BattleFixedPointRampReconfigure(4);
        }
        effect->angle += effect->spin;
        effect->frame++;
    }
}

void MagicDrawLight(void) {
    MagicEmblemEffect* effect = CURRENT_EFFECT;
    ModelRenderDesc* desc;
    SVECTOR unused; // the original reserves this space
    SVECTOR pos;
    MATRIX facing;
    VECTOR unusedToo; // the original reserves this space
    VECTOR direction;
    VECTOR normal;
    VECTOR axis;

    pos.vx = 0;
    pos.vy = 0;
    pos.vz = -effect->distance;
    direction.vx = g_BattleCameraPos.vx - effect->pos.vx;
    direction.vy = 0;
    direction.vz = g_BattleCameraPos.vz - effect->pos.vz;
    VectorNormal(&direction, &normal);
    MagicRotateAboutAxis(MagicGetRotationAxis(&g_MagicLightFront, &normal, &axis), &facing, &axis);
    ApplyMatrixSV(&facing, &pos, &pos);
    pos.vx += effect->pos.vx;
    pos.vy += effect->pos.vy;
    pos.vz += effect->pos.vz;
    BattleSetBillboardMatrix(&pos, effect->size, 0);
    desc = EFFECT_MODEL;
    desc->model = g_MagicLightModel;
    desc->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
    desc->uvOffset = 0;
    desc->color = 0;
    desc->tpage = 0;
    desc->clut = 0;
    if (effect->frame < 8) {
        desc->color = (8 - effect->frame) * 512;
    } else if (effect->frame >= 43) {
        desc->color = (effect->frame - 43) * 512;
    }
    if (desc->color > 0x1000) {
        desc->color = 0x1000;
    }
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(desc, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 51) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicDrawCorner(void) {
    MagicEmblemEffect* effect = CURRENT_EFFECT;
    ModelRenderDesc* desc;
    SVECTOR rotation;
    SVECTOR offset;
    MATRIX matrix;
    MATRIX facing;
    VECTOR scale;
    VECTOR direction;
    VECTOR normal;
    VECTOR axis;
    s32 level;

    rotation.vx = 0;
    rotation.vy = 0;
    rotation.vz = effect->angle;
    RotMatrix(&rotation, &matrix);
    offset.vx = 0;
    offset.vy = -effect->height;
    offset.vz = -effect->distance;
    ApplyMatrixSV(&matrix, &offset, &offset);
    direction.vx = g_BattleCameraPos.vx - effect->pos.vx;
    direction.vy = 0;
    direction.vz = g_BattleCameraPos.vz - effect->pos.vz;
    VectorNormal(&direction, &normal);
    MagicRotateAboutAxis(MagicGetRotationAxis(&g_MagicCornerFront, &normal, &axis), &facing, &axis);
    MulMatrix0(&facing, &matrix, &matrix);
    ApplyMatrix(&facing, &offset, (VECTOR*)matrix.t);
    matrix.t[0] += effect->pos.vx;
    matrix.t[1] += effect->pos.vy;
    matrix.t[2] += effect->pos.vz;
    scale.vx = scale.vy = scale.vz = effect->size;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    desc = EFFECT_MODEL;
    desc->model = g_MagicCornerModel;
    desc->flags = MODEL_SEMI_TRANS;
    desc->uvOffset = 0;
    desc->color = level = 0x80;
    desc->tpage = 0x20;
    desc->clut = 0;
    if (effect->frame < 8) {
        desc->color = level - (8 - effect->frame) * 16;
    } else if (effect->frame >= effect->frames - 8) {
        desc->color = level - (effect->frame - (effect->frames - 8)) * 16;
    }
    g_MagicPrimBuffer = BattleModelAddPrims(desc, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= effect->frames) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame >= effect->frames - 17) {
            effect->angle += effect->spin;
            effect->height += effect->climb;
        }
        effect->frame++;
    }
}

void MagicAddCorners(void) {
    MagicEmblemEffect* effect;
    MagicEmblemEffect* corner;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    if (effect->frame == g_MagicCornerFrames[effect->index]) {
        if (effect->index < CORNER_COUNT) {
            corner = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawCorner)];
            corner->pos = effect->pos;
            corner->angle = effect->index << 10;
            corner->spin = 0x80;
            corner->distance = effect->distance;
            corner->height = (effect->height >> 1) + (effect->height >> 2);
            corner->size = effect->size;
            corner->climb = effect->height >> 3;
            corner->frames = 50 - g_MagicCornerFrames[effect->index];
            corner->index = effect->index;
            effect->index++;
        }
    }
    if (effect->index >= CORNER_COUNT) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicStartEmblem(s32 target, s32 caster) {
    MagicEmblemEffect* emblem;
    MagicEmblemEffect* child;
    s32 radius;

    emblem = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawEmblem)];
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &emblem->pos);
    radius = g_BattleModels[target].collisionRadius + 0xE0;
    if (radius > 0x4F2) {
        radius = 0x4F2;
    }
    emblem->distance = radius;
    emblem->spin = 0x30;
    emblem->angle = 0;
    emblem->size = 0x400;
    emblem->index = target;
    emblem->emblem = g_MagicEmblemCount;
    g_MagicEmblemCount++;
    child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawLight)];
    child->pos = emblem->pos;
    child->distance = emblem->distance;
    child->size = 0xBDA;
    child = &g_BattleEffectSlots[BattleEffectRegister(MagicAddCorners)];
    child->pos = emblem->pos;
    child->distance = emblem->distance;
    child->height = 500;
    child->size = 0x435;
    child->index = 0;
    SHATTER_WORK->model = g_MagicEmblemModel;
    SHATTER_WORK->emblem = emblem->emblem;
    MagicBreakModel(SHATTER_WORK);
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&emblem->pos), 0x86);
}

void MagicStart(s32 targets, s32 caster) {
    g_MagicPageTask = (s32*)&g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 6, MagicStartEmblem);
    g_MagicEmblemCount = 0;
}
