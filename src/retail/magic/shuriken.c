//! PSYQ=3.3 CC1=2.6.3
#include "weapon_throw.h"

// Yuffie's weapons: thrown straight through the target, thrown and caught again, thrown to hit the target
// as a shower of copies, or a volley spread over all the targets.

typedef struct {
    s32 actor;
    SVECTOR pos; // pad holds the radius
    s32 hits;
    s32 pad10;
} MagicShurikenTarget;

enum { VOLLEY_THROW, VOLLEY_SHUFFLE, VOLLEY_DONE };

extern s32 g_MagicTargetCount;
extern s32 g_MagicTargetMask;
extern MagicShurikenTarget g_MagicVolleyTargets[6];
extern s32 g_MagicVolleyOrder[6];
extern s32 g_MagicVolleyIndex;
extern s32 g_MagicVolleyState;
extern s32 g_MagicVolleyHits; // for each target

void MagicDrawThrow(void) {
    MagicThrowEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;
    MATRIX facing;
    VECTOR offset;
    VECTOR axis;

    rotation.vx = 0;
    rotation.vy = effect->angle;
    rotation.vz = -0x400;
    RotMatrixYXZ(&rotation, &matrix);
    PLACE_THROW(matrix, effect, facing, axis);
    SET_THROW_MODEL(matrix, offset, 0);
    DRAW_THROW_MODEL(effect, 22, 512);
    if (!g_BattlePaused) {
        MOVE_THROW(effect);
        effect->angle += effect->spin;
        effect->frame++;
    }
}

// Comes back half way through.
void MagicDrawReturn(void) {
    MagicThrowEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;
    MATRIX facing;
    VECTOR offset;
    VECTOR axis;

    rotation.vx = 0;
    rotation.vy = effect->angle;
    rotation.vz = -0x400;
    RotMatrixYXZ(&rotation, &matrix);
    PLACE_THROW(matrix, effect, facing, axis);
    SET_THROW_MODEL(matrix, offset, 0);
    ADD_THROW_MODEL(SCRATCH_MODEL);
    if (effect->frame >= 24) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame < 12) {
            MOVE_THROW(effect);
            effect->angle += effect->spin;
        } else if (effect->frame < 24) {
            effect->pos.vx -= effect->velocity.vx;
            effect->pos.vy -= effect->velocity.vy;
            effect->pos.vz -= effect->velocity.vz;
            effect->angle += effect->spin;
        }
        if (effect->frame == 6) {
            BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&g_MagicTargetPos), 0x159);
        }
        effect->frame++;
    }
}

void MagicDrawLaunch(void) {
    MagicThrowEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;
    MATRIX facing;
    VECTOR offset;
    VECTOR axis;

    rotation.vx = effect->angle;
    rotation.vy = 0;
    rotation.vz = 0;
    RotMatrixYXZ(&rotation, &matrix);
    PLACE_THROW(matrix, effect, facing, axis);
    SET_THROW_MODEL(matrix, offset, 0);
    FADE_THROW_MODEL(effect, 2, 512);
    ADD_THROW_MODEL(SCRATCH_MODEL);
    if (effect->frame >= 4) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        MOVE_THROW(effect);
        effect->angle += effect->spin;
        effect->frame++;
    }
}

// One of the shower: flies into the target and sticks there until all of them have arrived.
void MagicDrawRain(void) {
    MagicThrowEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;
    MATRIX facing;
    VECTOR offset;
    VECTOR axis;
    ModelRenderDesc* blade; // without this variable the registers differ

    rotation.vx = effect->angle;
    rotation.vy = 0;
    rotation.vz = 0;
    RotMatrixYXZ(&rotation, &matrix);
    PLACE_THROW(matrix, effect, facing, axis);
    SET_THROW_VIEW(matrix, offset, 0);
    blade = SCRATCH_MODEL;
    INIT_THROW_MODEL(blade);
    if (effect->frame < 4) {
        SCRATCH_MODEL->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
        SCRATCH_MODEL->color = 0x1000 - effect->frame * 1024;
    } else if (effect->frame >= effect->u.lifetime - 4) {
        SCRATCH_MODEL->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
        SCRATCH_MODEL->color = (effect->frame - (effect->u.lifetime - 4)) * 1024;
    }
    ADD_THROW_MODEL(blade);
    if (effect->frame >= effect->u.lifetime) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame < 4) {
            MOVE_THROW(effect);
            effect->angle += effect->spin;
        }
        if (effect->frame == 4) {
            BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&g_MagicTargetPos), 0x159);
        }
        effect->frame++;
    }
}

void MagicDrawVolley(void) {
    MagicThrowEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;
    MATRIX facing;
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
    MagicRotateAboutAxis(MagicGetRotationAxis(&g_MagicForward, &offset, &axis), &facing, &axis);
    MulMatrix2(&facing, &matrix);
    scale.vx = scale.vy = scale.vz = 0xCCC;
    ScaleMatrix(&matrix, &scale);
    SET_THROW_MODEL(matrix, offset, 0);
    FADE_THROW_MODEL(effect, 6, 1024);
    ADD_THROW_MODEL(SCRATCH_MODEL);
    if (effect->frame >= 10) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame < 4) {
            MOVE_THROW(effect);
        }
        effect->frame++;
    }
}

void MagicUpdateThrow(void) {
    MagicThrowEffect* effect = CURRENT_EFFECT;
    MagicThrowEffect* child;
    VECTOR direction; // unused: the throw keeps its direction in g_MagicThrowDirection
    s32 speed;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        LAUNCH_THROW(child, speed, MagicDrawThrow, 6);
        SET_THROW_VELOCITY(child, speed);
        child->angle = 0;
        child->spin = 700;
    }
    UPDATE_THROW_HIT(effect, 7, 0x159);
}

void MagicUpdateReturn(void) {
    MagicThrowEffect* effect = CURRENT_EFFECT;
    MagicThrowEffect* child;
    VECTOR direction; // unused: the throw keeps its direction in g_MagicThrowDirection
    s32 speed;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        LAUNCH_THROW(child, speed, MagicDrawReturn, 4);
        SET_THROW_VELOCITY(child, speed);
        child->angle = 0;
        child->spin = 700;
    }
    UPDATE_THROW_HIT(effect, 20, 0x159);
}

void MagicUpdateRain(void) {
    MagicThrowEffect* effect = CURRENT_EFFECT;
    MagicThrowEffect* child;
    VECTOR direction; // unused: the throw keeps its direction in g_MagicThrowDirection
    s32 speed;
    s32 radius;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        SET_THROW_DIRECTION(g_MagicTargetPos);
        VectorNormal(&g_MagicThrowDirection, &g_MagicThrowDirection);
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawLaunch)];
        child->pos = g_MagicCasterPos;
        SET_THROW_VELOCITY(child, 300);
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
        radius = (speed * g_MagicThrowDirection.vx) >> 12;
        child->velocity.vx = radius;
        child->pos.vx -= radius * 4;
        radius = (speed * g_MagicThrowDirection.vy) >> 12;
        child->velocity.vy = radius;
        child->pos.vy -= radius * 4;
        radius = (speed * g_MagicThrowDirection.vz) >> 12;
        child->velocity.vz = radius;
        child->pos.vz -= radius * 4;
        child->angle = rand() % 200 + 300;
        child->spin = rand() % 300 + 400;
        child->u.lifetime = 29 - effect->frame;
    }
    UPDATE_THROW_HIT(effect, 26, 0x155);
}

// Two blades a frame, each round of them over the targets in another order.
void MagicUpdateVolley(void) {
    MagicThrowEffect* effect = CURRENT_EFFECT;
    MagicThrowEffect* child;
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
        for (count = 0, i = 0; i < NUM_BATTLE_ACTOR; i++) {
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
        BattleAkaoCommand(AKAO_PLAY_SOUND, AKAO_PAN_CENTER, 0x2A0);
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
            LAUNCH_THROW_TO(pos, child, speed, MagicDrawVolley, 4);
            SET_THROW_VELOCITY(child, speed);
            child->u.lifetime = 30 - effect->frame;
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
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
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
    MagicThrowEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;

    effect->startFrame = EFFECT_DONE;
    AIM_THROW(rotation, matrix);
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
    effect->u.lifetime = 0;
}
