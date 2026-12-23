//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

// Yuffie's weapons: thrown straight through the target, thrown and caught again, thrown up to rain
// down on the target, or a volley spread over all the targets.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 angle;
    s16 spin;
    s16 pad18[2];
    s16 lifetime;
    s16 pad1E;
} MagicShurikenEffect;

typedef struct {
    s32 actor;
    SVECTOR pos; // pad holds the radius
    s32 hits;
    s32 pad10;
} MagicShurikenTarget;

enum { VOLLEY_THROW, VOLLEY_SHUFFLE, VOLLEY_DONE };

#define SHURIKEN ((ModelRenderDesc*)0x1F800000)

extern MagicShurikenEffect g_BattleEffectSlots[];
extern VECTOR g_MagicForward;
extern s32 g_MagicTargetCount;
extern s32 g_MagicTargetMask;
extern s32 g_MagicFirstTarget;
extern s32 g_MagicCaster;
extern SVECTOR g_MagicTargetPos;
extern SVECTOR g_MagicCasterPos; // pad holds the way the caster looks
extern VECTOR g_MagicCasterForward;
extern VECTOR g_MagicFlight; // direction of the throw
extern s32* g_MagicWeaponResource;
extern s32 g_MagicWeaponVariant;
extern MagicShurikenTarget g_MagicVolleyTargets[6];
extern s32 g_MagicVolleyOrder[6];
extern s32 g_MagicVolleyIndex;
extern s32 g_MagicVolleyState;
extern s32 g_MagicVolleyHits; // for each target

s32 MagicGetRotationAxis(VECTOR* from, VECTOR* to, VECTOR* axis);
void MagicRotateAboutAxis(s32 angle, MATRIX* matrix, VECTOR* axis);

// Turns the weapon into the direction of the flight and starts its description.
#define PLACE_SHURIKEN()                                                                                               \
    matrix.t[0] = effect->pos.vx;                                                                                      \
    matrix.t[1] = effect->pos.vy;                                                                                      \
    matrix.t[2] = effect->pos.vz;                                                                                      \
    MagicRotateAboutAxis(MagicGetRotationAxis(&g_MagicForward, &g_MagicFlight, &axis), &turn, &axis);                  \
    MulMatrix2(&turn, &matrix);                                                                                        \
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);                                                                \
    SetRotMatrix(&matrix);                                                                                             \
    offset.vx = 0;                                                                                                     \
    offset.vy = 0;                                                                                                     \
    offset.vz = 0;                                                                                                     \
    ApplyMatrixLV(&matrix, &offset, &offset);                                                                          \
    matrix.t[0] += offset.vx;                                                                                          \
    matrix.t[1] += offset.vy;                                                                                          \
    matrix.t[2] += offset.vz;                                                                                          \
    SetTransMatrix(&matrix)

#define INIT_SHURIKEN(desc)                                                                                            \
    (desc)->model = g_MagicWeaponResource;                                                                             \
    SHURIKEN->flags = MODEL_DEPTH_CUE;                                                                                 \
    SHURIKEN->uvOffset = 0;                                                                                            \
    SHURIKEN->color = 0;                                                                                               \
    SHURIKEN->tpage = 0;                                                                                               \
    SHURIKEN->clut = 0

#define DRAW_SHURIKEN(desc)                                                                                            \
    SetFarColor(0, 0, 0);                                                                                              \
    g_MagicPrimBuffer = BattleModelAddPrims(desc, g_cDb->ot, 12, g_MagicPrimBuffer)

void MagicDrawThrow(void) {
    MagicShurikenEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    SVECTOR rotation;
    MATRIX matrix;
    MATRIX turn;
    VECTOR offset;
    VECTOR axis;

    rotation.vx = 0;
    rotation.vy = effect->angle;
    rotation.vz = -0x400;
    RotMatrixYXZ(&rotation, &matrix);
    PLACE_SHURIKEN();
    INIT_SHURIKEN(SHURIKEN);
    if (effect->frame >= 22) {
        SHURIKEN->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
        SHURIKEN->color = (effect->frame - 22) * 512;
    }
    DRAW_SHURIKEN(SHURIKEN);
    if (effect->frame >= 30) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->angle += effect->spin;
        effect->frame++;
    }
}

// Comes back half way through.
void MagicDrawReturn(void) {
    MagicShurikenEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    SVECTOR rotation;
    MATRIX matrix;
    MATRIX turn;
    VECTOR offset;
    VECTOR axis;

    rotation.vx = 0;
    rotation.vy = effect->angle;
    rotation.vz = -0x400;
    RotMatrixYXZ(&rotation, &matrix);
    PLACE_SHURIKEN();
    INIT_SHURIKEN(SHURIKEN);
    DRAW_SHURIKEN(SHURIKEN);
    if (effect->frame >= 24) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame < 12) {
            effect->pos.vx += effect->velocity.vx;
            effect->pos.vy += effect->velocity.vy;
            effect->pos.vz += effect->velocity.vz;
            effect->angle += effect->spin;
        } else if (effect->frame < 24) {
            effect->pos.vx -= effect->velocity.vx;
            effect->pos.vy -= effect->velocity.vy;
            effect->pos.vz -= effect->velocity.vz;
            effect->angle += effect->spin;
        }
        if (effect->frame == 6) {
            BattleAkaoCommand(0x20, BattlePositionToStereoPan(&g_MagicTargetPos), 0x159);
        }
        effect->frame++;
    }
}

void MagicDrawLaunch(void) {
    MagicShurikenEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    SVECTOR rotation;
    MATRIX matrix;
    MATRIX turn;
    VECTOR offset;
    VECTOR axis;

    rotation.vx = effect->angle;
    rotation.vy = 0;
    rotation.vz = 0;
    RotMatrixYXZ(&rotation, &matrix);
    PLACE_SHURIKEN();
    INIT_SHURIKEN(SHURIKEN);
    if (effect->frame >= 2) {
        SHURIKEN->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
        SHURIKEN->color = (effect->frame - 2) * 512;
    }
    DRAW_SHURIKEN(SHURIKEN);
    if (effect->frame >= 4) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->angle += effect->spin;
        effect->frame++;
    }
}

// Flies into the target and sticks there until all of them have come down.
void MagicDrawRain(void) {
    MagicShurikenEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    SVECTOR rotation;
    MATRIX matrix;
    MATRIX turn;
    VECTOR offset;
    VECTOR axis;
    ModelRenderDesc* blade;

    rotation.vx = effect->angle;
    rotation.vy = 0;
    rotation.vz = 0;
    RotMatrixYXZ(&rotation, &matrix);
    PLACE_SHURIKEN();
    blade = SHURIKEN;
    INIT_SHURIKEN(blade);
    if (effect->frame < 4) {
        SHURIKEN->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
        SHURIKEN->color = 0x1000 - effect->frame * 1024;
    } else if (effect->frame >= effect->lifetime - 4) {
        SHURIKEN->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
        SHURIKEN->color = (effect->frame - (effect->lifetime - 4)) * 1024;
    }
    DRAW_SHURIKEN(blade);
    if (effect->frame >= effect->lifetime) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame < 4) {
            effect->pos.vx += effect->velocity.vx;
            effect->pos.vy += effect->velocity.vy;
            effect->pos.vz += effect->velocity.vz;
            effect->angle += effect->spin;
        }
        if (effect->frame == 4) {
            BattleAkaoCommand(0x20, BattlePositionToStereoPan(&g_MagicTargetPos), 0x159);
        }
        effect->frame++;
    }
}

void MagicDrawVolley(void) {
    MagicShurikenEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    SVECTOR rotation;
    MATRIX matrix;
    MATRIX turn;
    VECTOR scale;
    VECTOR offset;
    VECTOR axis;

    rotation.vx = 0;
    rotation.vy = 0;
    rotation.vz = 0x400;
    RotMatrix(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    offset.vx = effect->velocity.vx;
    offset.vy = effect->velocity.vy;
    offset.vz = effect->velocity.vz;
    VectorNormal(&offset, &offset);
    MagicRotateAboutAxis(MagicGetRotationAxis(&g_MagicForward, &offset, &axis), &turn, &axis);
    MulMatrix2(&turn, &matrix);
    scale.vx = scale.vy = scale.vz = 0xCCC;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    offset.vx = 0;
    offset.vy = 0;
    offset.vz = 0;
    ApplyMatrixLV(&matrix, &offset, &offset);
    matrix.t[0] += offset.vx;
    matrix.t[1] += offset.vy;
    matrix.t[2] += offset.vz;
    SetTransMatrix(&matrix);
    INIT_SHURIKEN(SHURIKEN);
    if (effect->frame >= 6) {
        SHURIKEN->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
        SHURIKEN->color = (effect->frame - 6) * 1024;
    }
    DRAW_SHURIKEN(SHURIKEN);
    if (effect->frame >= 10) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame < 4) {
            effect->pos.vx += effect->velocity.vx;
            effect->pos.vy += effect->velocity.vy;
            effect->pos.vz += effect->velocity.vz;
        }
        effect->frame++;
    }
}

void MagicUpdateThrow(void) {
    MagicShurikenEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicShurikenEffect* child;
    VECTOR unused; // the original reserves this space
    s32 speed;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        g_MagicFlight.vx = g_MagicTargetPos.vx - g_MagicCasterPos.vx;
        g_MagicFlight.vy = g_MagicTargetPos.vy - g_MagicCasterPos.vy;
        g_MagicFlight.vz = g_MagicTargetPos.vz - g_MagicCasterPos.vz;
        speed = SquareRoot0(VectorNormal(&g_MagicFlight, &g_MagicFlight)) / 6;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawThrow)];
        child->pos = g_MagicCasterPos;
        child->velocity.vx = (speed * g_MagicFlight.vx) >> 12;
        child->velocity.vy = (speed * g_MagicFlight.vy) >> 12;
        child->velocity.vz = (speed * g_MagicFlight.vz) >> 12;
        child->angle = 0;
        child->spin = 700;
    }
    if (effect->frame == 7) {
        BattleQueueTargetImpact(g_MagicFirstTarget);
        BattleAkaoCommand(0x20, BattlePositionToStereoPan(&g_MagicTargetPos), 0x159);
    }
    if (effect->frame >= 30) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicUpdateReturn(void) {
    MagicShurikenEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicShurikenEffect* child;
    VECTOR unused; // the original reserves this space
    s32 speed;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        g_MagicFlight.vx = g_MagicTargetPos.vx - g_MagicCasterPos.vx;
        g_MagicFlight.vy = g_MagicTargetPos.vy - g_MagicCasterPos.vy;
        g_MagicFlight.vz = g_MagicTargetPos.vz - g_MagicCasterPos.vz;
        speed = SquareRoot0(VectorNormal(&g_MagicFlight, &g_MagicFlight)) / 4;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawReturn)];
        child->pos = g_MagicCasterPos;
        child->velocity.vx = (speed * g_MagicFlight.vx) >> 12;
        child->velocity.vy = (speed * g_MagicFlight.vy) >> 12;
        child->velocity.vz = (speed * g_MagicFlight.vz) >> 12;
        child->angle = 0;
        child->spin = 700;
    }
    if (effect->frame == 20) {
        BattleQueueTargetImpact(g_MagicFirstTarget);
        BattleAkaoCommand(0x20, BattlePositionToStereoPan(&g_MagicTargetPos), 0x159);
    }
    if (effect->frame >= 30) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicUpdateRain(void) {
    MagicShurikenEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicShurikenEffect* child;
    VECTOR unused; // the original reserves this space
    s32 speed;
    s32 radius;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        g_MagicFlight.vx = g_MagicTargetPos.vx - g_MagicCasterPos.vx;
        g_MagicFlight.vy = g_MagicTargetPos.vy - g_MagicCasterPos.vy;
        g_MagicFlight.vz = g_MagicTargetPos.vz - g_MagicCasterPos.vz;
        VectorNormal(&g_MagicFlight, &g_MagicFlight);
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawLaunch)];
        child->pos = g_MagicCasterPos;
        child->velocity.vx = (g_MagicFlight.vx * 300) >> 12;
        child->velocity.vy = (g_MagicFlight.vy * 300) >> 12;
        child->velocity.vz = (g_MagicFlight.vz * 300) >> 12;
        child->angle = 0;
        child->spin = 700;
    }
    if (effect->frame >= 7 && effect->frame < 14) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRain)];
        child->pos = g_MagicTargetPos;
        radius = g_BattleModels[g_MagicFirstTarget].collisionRadius;
        child->pos.vx += rand() % (radius * 2) - radius;
        child->pos.vy += rand() % (radius * 2) - radius;
        child->pos.vz += rand() % (radius * 2) - radius;
        speed = rand() % 150 + 300;
        radius = (speed * g_MagicFlight.vx) >> 12;
        child->velocity.vx = radius;
        child->pos.vx -= radius * 4;
        radius = (speed * g_MagicFlight.vy) >> 12;
        child->velocity.vy = radius;
        child->pos.vy -= radius * 4;
        radius = (speed * g_MagicFlight.vz) >> 12;
        child->velocity.vz = radius;
        child->pos.vz -= radius * 4;
        child->angle = rand() % 200 + 300;
        child->spin = rand() % 300 + 400;
        child->lifetime = 29 - effect->frame;
    }
    if (effect->frame == 26) {
        BattleQueueTargetImpact(g_MagicFirstTarget);
        BattleAkaoCommand(0x20, BattlePositionToStereoPan(&g_MagicTargetPos), 0x155);
    }
    if (effect->frame >= 30) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

// Two blades a frame, each round of them over the targets in another order.
void MagicUpdateVolley(void) {
    MagicShurikenEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicShurikenEffect* child;
    SVECTOR pos;
    s32 radius;
    s32 value; // radius of a target, or the place to swap with
    s32 speed; // also the number of targets done
    s32 count; // of the targets, or one of them
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        for (count = 0, i = 0; i < 10; i++) {
            if ((1 << i) & g_MagicTargetMask) {
                g_MagicVolleyTargets[count].actor = i;
                BattleGetPartPosition(i, g_BattleModels[i].boneIndices[0], &g_MagicVolleyTargets[count].pos);
                value = g_BattleModels[i].collisionRadius;
                if (value > 1200) {
                    value = 1200;
                }
                g_MagicVolleyTargets[count].pos.pad = value;
                g_MagicVolleyTargets[count].hits = 0;
                count++;
            }
        }
        g_MagicTargetCount = count;
        g_MagicVolleyState = VOLLEY_SHUFFLE;
        g_MagicVolleyHits = 24 / count;
        BattleAkaoCommand(0x20, 0x40, 0x2A0);
    }
    if (g_MagicVolleyState == VOLLEY_SHUFFLE) {
        switch (g_MagicTargetCount) {
        case 1:
            g_MagicVolleyOrder[0] = 0;
            break;
        case 0:
            break;
        case 2:
            i = rand() % 2;
            g_MagicVolleyOrder[0] = i;
            g_MagicVolleyOrder[1] = (i + 1) & 1;
            break;
        default:
            for (i = 0; i < g_MagicTargetCount; i++) {
                g_MagicVolleyOrder[i] = i;
            }
            for (i = 0; i < g_MagicTargetCount; i++) {
                count = g_MagicTargetCount - i;
                if (count < 2) {
                    break;
                }
                value = rand() % count + i;
                count = g_MagicVolleyOrder[i];
                g_MagicVolleyOrder[i] = g_MagicVolleyOrder[value];
                g_MagicVolleyOrder[value] = count;
            }
            break;
        }
        g_MagicVolleyState = VOLLEY_THROW;
        g_MagicVolleyIndex = 0;
    }
    i = 0;
    if (g_MagicVolleyState == VOLLEY_THROW) {
        count = g_MagicVolleyOrder[g_MagicVolleyIndex];
        radius = g_MagicVolleyTargets[count].pos.pad;
        for (; i < 2; i++) {
            g_MagicVolleyTargets[count].hits++;
            if (g_MagicVolleyTargets[count].hits > g_MagicVolleyHits) {
                break;
            }
            pos = g_MagicVolleyTargets[count].pos;
            pos.vx += rand() % (radius * 2) - radius;
            pos.vy += rand() % (radius * 2) - radius;
            pos.vz += rand() % (radius * 2) - radius;
            g_MagicFlight.vx = pos.vx - g_MagicCasterPos.vx;
            g_MagicFlight.vy = pos.vy - g_MagicCasterPos.vy;
            g_MagicFlight.vz = pos.vz - g_MagicCasterPos.vz;
            speed = SquareRoot0(VectorNormal(&g_MagicFlight, &g_MagicFlight)) / 4;
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawVolley)];
            child->pos = g_MagicCasterPos;
            child->velocity.vx = (speed * g_MagicFlight.vx) >> 12;
            child->velocity.vy = (speed * g_MagicFlight.vy) >> 12;
            child->velocity.vz = (speed * g_MagicFlight.vz) >> 12;
            child->lifetime = 30 - effect->frame;
        }
        if (++g_MagicVolleyIndex >= g_MagicTargetCount) {
            for (speed = 0, i = 0; i < g_MagicTargetCount; i++) {
                if (g_MagicVolleyTargets[i].hits >= g_MagicVolleyHits) {
                    speed++;
                }
            }
            if (speed >= g_MagicTargetCount) {
                g_MagicVolleyState = VOLLEY_DONE;
            } else {
                g_MagicVolleyState = VOLLEY_SHUFFLE;
            }
        }
    }
    if (effect->frame == 25) {
        for (i = 0; i < 10; i++) {
            if ((1 << i) & g_MagicTargetMask) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (effect->frame >= 30) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicBeginAnimation(void) {
    MagicShurikenEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    SVECTOR rotation;
    MATRIX matrix;

    effect->startFrame = EFFECT_DONE;
    BattleGetPartPosition(g_MagicFirstTarget, g_BattleModels[g_MagicFirstTarget].boneIndices[0], &g_MagicTargetPos);
    BattleGetPartPosition(g_MagicCaster, g_BattleModels[g_MagicCaster].boneIndices[0], &g_MagicCasterPos);
    g_MagicCasterPos.pad = g_BattleModels[g_MagicCaster].rootRot.vy;
    rotation.vx = 0;
    rotation.vy = g_MagicCasterPos.pad;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    ApplyMatrixLV(&matrix, &g_MagicForward, &g_MagicCasterForward);
    switch (g_MagicWeaponVariant) {
    case 0:
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateThrow)];
        break;
    case 1:
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateReturn)];
        break;
    case 2:
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateRain)];
        break;
    case 3:
        effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateVolley)];
        break;
    }
    effect->lifetime = 0;
}
