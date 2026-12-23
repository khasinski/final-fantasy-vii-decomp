//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    s16 tilt;
    s16 angle; // around the target
    s16 start; // the angle it started from
    s16 spin;
    s16 roll;
    s16 radius;
    s16 size; // of the shape: how far it has changed to the next one
    s16 growth;
    s16 route; // to the camera
    s16 pad1E;
} MagicHeistEffect;

#define SHAPE_VERTICES 130
#define MAX_TARGET_RADIUS 1900
#define CIRCLE_FRAMES 20
#define THIEF_FRAMES 41
#define WINGS_DISTANCE 60 // from the thief, reached at 3 a frame

// Where a thief leaves its circle, seen from the camera. From there it flies past the camera.
enum MagicHeistRoute {
    ROUTE_NONE, // it still circles
    ROUTE_RIGHT,
    ROUTE_FAR,
    ROUTE_LEFT,
    ROUTE_NEAR,
};

extern MagicHeistEffect g_BattleEffectSlots[];
extern s32 g_MagicTargets;
extern SVECTOR g_MagicVertices[SHAPE_VERTICES]; // of the thief
extern SVECTOR g_MagicFlyShape[SHAPE_VERTICES];

s32 MagicGetRotationAxis(VECTOR* from, VECTOR* to, VECTOR* axis);
void MagicSelectPage(void);

extern SVECTOR g_BattleCameraPos;
extern s32 g_MagicThiefModel[];
extern s32 g_MagicWingsModel[];
extern SVECTOR g_MagicCircleShape[SHAPE_VERTICES];
extern SVECTOR g_MagicEndShape[SHAPE_VERTICES];
extern SVECTOR g_MagicShapeChange[SHAPE_VERTICES];
extern MagicHeistEffect* g_MagicPageTask;
extern u_long g_MagicTexture[];

// Circles the target, then flies past the camera.
void MagicDrawThief(void) {
    SVECTOR rotation;
    SVECTOR turn;
    SVECTOR offset;
    MATRIX matrix;
    MATRIX view;
    MATRIX wings;
    VECTOR scale;
    VECTOR direction;
    VECTOR camera;
    VECTOR axis;
    MagicHeistEffect* effect = CURRENT_EFFECT;
    s32 value;
    s32 steps;

    rotation.vx = effect->roll;
    rotation.vy = effect->tilt - 0x400 + effect->start;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    rotation.vz = effect->spin;
    RotMatrix(&rotation, &wings);
    turn.vx = 0;
    turn.vy = effect->angle + effect->start;
    turn.vz = 0;
    RotMatrix(&turn, &view);
    offset.vx = effect->radius;
    offset.vy = 0;
    offset.vz = 0;
    ApplyMatrix(&view, &offset, (VECTOR*)matrix.t);
    value = effect->frame * 3;
    offset.vx += value > WINGS_DISTANCE ? WINGS_DISTANCE : value;
    ApplyMatrix(&view, &offset, (VECTOR*)wings.t);
    matrix.t[0] += effect->pos.vx;
    matrix.t[1] += effect->pos.vy;
    matrix.t[2] += effect->pos.vz;
    wings.t[0] += effect->pos.vx;
    wings.t[1] += effect->pos.vy;
    wings.t[2] += effect->pos.vz;
    if (effect->route == ROUTE_NONE && effect->frame >= CIRCLE_FRAMES) {
        direction.vx = effect->pos.vx - matrix.t[0];
        direction.vy = 0;
        direction.vz = effect->pos.vz - matrix.t[2];
        camera.vx = g_BattleCameraTarget.vx - g_BattleCameraPos.vx;
        camera.vy = 0;
        camera.vz = g_BattleCameraTarget.vz - g_BattleCameraPos.vz;
        VectorNormal(&direction, &direction);
        VectorNormal(&camera, &camera);
        value = MagicGetRotationAxis(&camera, &direction, &axis);
        if (value <= 0x80) {
            effect->route = ROUTE_NEAR;
        }
        if (value >= 0x780 && value <= 0x880) {
            effect->route = ROUTE_FAR;
        }
        if (value >= 0x380 && value <= 0x480) {
            if (axis.vy > 0) {
                effect->route = ROUTE_LEFT;
            } else {
                effect->route = ROUTE_RIGHT;
            }
        }
    }
    if (effect->route != ROUTE_NONE) {
        switch (effect->route) {
        case ROUTE_FAR:
            steps = 16;
            turn.vx = 0x40;
            turn.vy = -0x50;
            turn.vz = 0;
            break;
        case ROUTE_LEFT:
            steps = 12;
            turn.vx = 0x20;
            turn.vy = 0x40;
            turn.vz = 0;
            break;
        case ROUTE_NEAR:
            steps = 10;
            turn.vx = -0x40;
            turn.vy = -0x60;
            turn.vz = 0;
            break;
        case ROUTE_RIGHT:
            steps = 21;
            turn.vx = -0x50;
            turn.vy = 0x60;
            turn.vz = 0;
            break;
        }
        RotMatrix(&turn, &view);
        offset.vx = g_BattleCameraPos.vx - g_BattleCameraTarget.vx;
        offset.vy = g_BattleCameraPos.vy - g_BattleCameraTarget.vy;
        offset.vz = g_BattleCameraPos.vz - g_BattleCameraTarget.vz;
        ApplyMatrixSV(&g_BattleWorldView.m, &offset, &offset);
        ApplyMatrixSV(&view, &offset, &offset);
        TransposeMatrix(&g_BattleWorldView.m, &view);
        ApplyMatrixSV(&view, &offset, &offset);
        offset.vx += g_BattleCameraTarget.vx;
        offset.vy += g_BattleCameraTarget.vy;
        offset.vz += g_BattleCameraTarget.vz;
        value = effect->frame - CIRCLE_FRAMES;
        matrix.t[0] += (offset.vx - matrix.t[0]) / steps * value;
        matrix.t[1] += (offset.vy - matrix.t[1]) / steps * value;
        matrix.t[2] += (offset.vz - matrix.t[2]) / steps * value;
        wings.t[0] += (offset.vx - wings.t[0]) / steps * value;
        wings.t[1] += (offset.vy - wings.t[1]) / steps * value;
        wings.t[2] += (offset.vz - wings.t[2]) / steps * value;
    }
    scale.vx = scale.vy = scale.vz = effect->size;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    ScaleMatrix(&view, &scale);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SCRATCH_MODEL->model = g_MagicThiefModel;
    SCRATCH_MODEL->flags = MODEL_DEPTH_CUE;
    SCRATCH_MODEL->uvOffset = 0;
    SCRATCH_MODEL->color = 0;
    SCRATCH_MODEL->tpage = 0;
    SCRATCH_MODEL->clut = 0;
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    CompMatrix(&g_BattleWorldView.m, &wings, &view);
    view.t[2] -= effect->frame * 2;
    ScaleMatrix(&view, &scale);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SCRATCH_MODEL->model = g_MagicWingsModel;
    g_MagicPrimBuffer = BattleModelAddPrims(SCRATCH_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= THIEF_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->tilt -= 0x100;
        effect->spin += 0x180;
        if (effect->route != ROUTE_NONE) {
            effect->tilt += 0x180;
            effect->roll += 0x40;
        }
        if (effect->route == ROUTE_NONE) {
            effect->angle -= 0x100;
        }
        if (effect->frame < CIRCLE_FRAMES) {
            effect->size += effect->growth;
        }
        if (effect->frame < CIRCLE_FRAMES || effect->route != ROUTE_NONE) {
            effect->frame++;
        }
    }
}

void MagicSetShape(SVECTOR* shape) {
    s32 i;

    for (i = 0; i < SHAPE_VERTICES; i++) {
        g_MagicVertices[i] = shape[i];
    }
}

void MagicSubShape(SVECTOR* from, SVECTOR* to, SVECTOR* change) {
    s32 i;

    for (i = 0; i < SHAPE_VERTICES; i++) {
        change[i].vx = to[i].vx - from[i].vx;
        change[i].vy = to[i].vy - from[i].vy;
        change[i].vz = to[i].vz - from[i].vz;
    }
}

// Bends the thief from one shape to the next, then hits the targets.
void MagicUpdateShape(void) {
    MagicHeistEffect* effect;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    if (effect->frame < 7) {
        if (effect->frame == 1) {
            effect->size = 0;
            effect->growth = 0x1000 / 6;
            MagicSubShape(g_MagicFlyShape, g_MagicCircleShape, g_MagicShapeChange);
        }
        MagicSetShape(g_MagicFlyShape);
    } else {
        if (effect->frame == 7) {
            effect->size = 0;
            effect->growth = 0x1000 / 5;
            MagicSubShape(g_MagicCircleShape, g_MagicEndShape, g_MagicShapeChange);
        }
        MagicSetShape(g_MagicCircleShape);
    }
    gteMIMefunc(g_MagicVertices, g_MagicShapeChange, SHAPE_VERTICES, effect->size);
    if (effect->frame == CIRCLE_FRAMES) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((1 << i) & g_MagicTargets) {
                BattleQueueTargetImpact(i);
            }
        }
        effect->startFrame = EFFECT_DONE;
    }
    effect->size += effect->growth;
    if (effect->size > 0x1000) {
        effect->size = 0x1000;
    }
    effect->frame++;
}

// Another thief like the first one, which starts at a different angle.
#define SPAWN_THIEF(effect, first, startAngle)                                                                         \
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawThief)];                                               \
    effect->pos = first->pos;                                                                                          \
    effect->tilt = effect->angle = effect->spin = effect->roll = 0;                                                    \
    effect->start = startAngle;                                                                                        \
    effect->radius = first->radius;                                                                                    \
    effect->size = first->size;                                                                                        \
    effect->growth = first->growth;                                                                                    \
    effect->route = ROUTE_NONE

// Four thieves, a quarter turn apart.
void MagicBeginAnimation(void) {
    MagicHeistEffect* first;
    MagicHeistEffect* effect;
    MagicHeistEffect* slots;
    s32 target;
    s32 count;
    s32 i;

    for (count = i = 0; i < NUM_BATTLE_ACTOR; i++) {
        if ((1 << i) & g_MagicTargets) {
            if (++count == 1) {
                target = i;
            }
        }
    }
    g_BattleEffectSlots[g_BattleEffectCursor].startFrame = EFFECT_DONE;
    BattleEffectRegister(MagicUpdateShape);
    slots = g_BattleEffectSlots;
    first = &slots[BattleEffectRegister(MagicDrawThief)];
    if (count == 1) {
        BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &first->pos);
        first->radius = g_BattleModels[target].collisionRadius + 0xE0;
        if (first->radius > MAX_TARGET_RADIUS) {
            first->radius = MAX_TARGET_RADIUS;
        }
    } else {
        BattleEntityGetCenter(g_MagicTargets, &first->pos);
        first->pos.vy = -0x380;
        first->radius = 0x540;
    }
    first->tilt = first->angle = first->spin = first->roll = 0;
    first->start = 0;
    first->size = 0x400;
    first->growth = 0x100;
    first->route = ROUTE_NONE;
    SPAWN_THIEF(effect, first, 0x400);
    SPAWN_THIEF(effect, first, 0x800);
    SPAWN_THIEF(effect, first, 0xC00);
    MagicSetShape(g_MagicFlyShape);
}

void MagicStart(s32 targets) {
    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicBeginAnimation);
    g_MagicTargets = targets;
    BattleAkaoCommand(AKAO_PLAY_SOUND, BattleEntityGetStereoPan(targets), 0x53);
}
