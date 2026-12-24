#ifndef RETAIL_MAGIC_WEAPON_THROW_H
#define RETAIL_MAGIC_WEAPON_THROW_H

#include "effect.h"

// Weapons that are thrown at one target (wpba, wpbi, wpcu, wpea, wpke, wpsi, wpyu).
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;      // pad: how far along the arc, or how fast it bounces off
    SVECTOR velocity; // pad: how much further along the arc in one frame
    s16 angle;
    s16 spin;
    s16 angleZ;
    s16 spinZ;
    union {
        s16 trail; // which one it draws, only in wpsi
        s16 lifetime; // in frames, only in shuriken.c
    } u;
    s16 pad1E;
} MagicThrowEffect;

#define THROW_FRAMES 30

extern MagicThrowEffect g_BattleEffectSlots[];
extern VECTOR g_MagicForward;
extern s32 g_MagicFirstTarget;
extern s32 g_MagicCaster;
extern s32* g_MagicWeaponResource;
extern s32 g_MagicWeaponVariant;
extern SVECTOR g_MagicTargetPos;
extern SVECTOR g_MagicCasterPos; // pad: the caster's yaw
extern VECTOR g_MagicCasterFront;
extern VECTOR g_MagicThrowDirection;

s32 MagicGetRotationAxis(VECTOR* from, VECTOR* to, VECTOR* axis);
void MagicRotateAboutAxis(s32 angle, MATRIX* matrix, VECTOR* axis);

// Puts the weapon at its place in the world and turns it towards its flight. "matrix" already has its own rotation.
#define PLACE_THROW(matrix, effect, facing, axis)                                                                      \
    matrix.t[0] = effect->pos.vx;                                                                                      \
    matrix.t[1] = effect->pos.vy;                                                                                      \
    matrix.t[2] = effect->pos.vz;                                                                                      \
    MagicRotateAboutAxis(MagicGetRotationAxis(&g_MagicForward, &g_MagicThrowDirection, &axis), &facing, &axis);        \
    MulMatrix2(&facing, &matrix)

// Moves the weapon "ahead" of its position along its own axis and sets the matrices of the GTE.
#define SET_THROW_VIEW(matrix, offset, ahead)                                                                          \
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);                                                                \
    SetRotMatrix(&matrix);                                                                                             \
    offset.vx = 0;                                                                                                     \
    offset.vy = 0;                                                                                                     \
    offset.vz = ahead;                                                                                                 \
    ApplyMatrixLV(&matrix, &offset, &offset);                                                                          \
    matrix.t[0] += offset.vx;                                                                                          \
    matrix.t[1] += offset.vy;                                                                                          \
    matrix.t[2] += offset.vz;                                                                                          \
    SetTransMatrix(&matrix)

// Starts the description of the weapon. "desc" is SCRATCH_MODEL or a variable with the same address (MagicDrawRain).
#define INIT_THROW_MODEL(desc)                                                                                         \
    (desc)->model = g_MagicWeaponResource;                                                                             \
    SCRATCH_MODEL->flags = MODEL_DEPTH_CUE;                                                                            \
    SCRATCH_MODEL->uvOffset = 0;                                                                                       \
    SCRATCH_MODEL->color = 0;                                                                                          \
    SCRATCH_MODEL->tpage = 0;                                                                                          \
    SCRATCH_MODEL->clut = 0

#define SET_THROW_MODEL(matrix, offset, ahead)                                                                         \
    SET_THROW_VIEW(matrix, offset, ahead);                                                                             \
    INIT_THROW_MODEL(SCRATCH_MODEL)

// Lets the weapon fade from the frame "start" on.
#define FADE_THROW_MODEL(effect, start, rate)                                                                          \
    if (effect->frame >= start) {                                                                                      \
        SCRATCH_MODEL->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;                                                     \
        SCRATCH_MODEL->color = (effect->frame - start) * rate;                                                         \
    }

#define ADD_THROW_MODEL(desc)                                                                                          \
    SetFarColor(0, 0, 0);                                                                                              \
    g_MagicPrimBuffer = BattleModelAddPrims(desc, g_cDb->ot, 12, g_MagicPrimBuffer)

// Draws the weapon, which fades from the frame "start" on.
#define DRAW_THROW_MODEL(effect, start, rate)                                                                          \
    FADE_THROW_MODEL(effect, start, rate)                                                                              \
    ADD_THROW_MODEL(SCRATCH_MODEL);                                                                                    \
    if (effect->frame >= THROW_FRAMES) {                                                                               \
        effect->startFrame = EFFECT_DONE;                                                                              \
    }

#define MOVE_THROW(effect)                                                                                             \
    effect->pos.vx += effect->velocity.vx;                                                                             \
    effect->pos.vy += effect->velocity.vy;                                                                             \
    effect->pos.vz += effect->velocity.vz

#define SET_THROW_DIRECTION(goal)                                                                                      \
    g_MagicThrowDirection.vx = goal.vx - g_MagicCasterPos.vx;                                                          \
    g_MagicThrowDirection.vy = goal.vy - g_MagicCasterPos.vy;                                                          \
    g_MagicThrowDirection.vz = goal.vz - g_MagicCasterPos.vz

// Starts the weapon at the caster; it needs "frames" to the goal.
#define LAUNCH_THROW_TO(goal, weapon, speed, draw, frames)                                                             \
    SET_THROW_DIRECTION(goal);                                                                                         \
    speed = SquareRoot0(VectorNormal(&g_MagicThrowDirection, &g_MagicThrowDirection)) / frames;                        \
    weapon = &g_BattleEffectSlots[BattleEffectRegister(draw)];                                                         \
    weapon->pos = g_MagicCasterPos

#define LAUNCH_THROW(weapon, speed, draw, frames)                                                                      \
    LAUNCH_THROW_TO(g_MagicTargetPos, weapon, speed, draw, frames)

#define SET_THROW_VELOCITY(weapon, speed)                                                                              \
    weapon->velocity.vx = (speed * g_MagicThrowDirection.vx) >> 12;                                                    \
    weapon->velocity.vy = (speed * g_MagicThrowDirection.vy) >> 12;                                                    \
    weapon->velocity.vz = (speed * g_MagicThrowDirection.vz) >> 12

// Hits the target at the frame "hit" and ends with the weapon.
#define UPDATE_THROW_HIT(effect, hit, sound)                                                                           \
    if (effect->frame == hit) {                                                                                        \
        BattleQueueTargetImpact(g_MagicFirstTarget);                                                                   \
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&g_MagicTargetPos), sound);                       \
    }                                                                                                                  \
    if (effect->frame >= THROW_FRAMES) {                                                                               \
        effect->startFrame = EFFECT_DONE;                                                                              \
    }                                                                                                                  \
    effect->frame++

// Finds the caster, the target and where the caster looks.
#define AIM_THROW(rotation, matrix)                                                                                    \
    BattleGetPartPosition(g_MagicFirstTarget, g_BattleModels[g_MagicFirstTarget].boneIndices[0], &g_MagicTargetPos);   \
    BattleGetPartPosition(g_MagicCaster, g_BattleModels[g_MagicCaster].boneIndices[0], &g_MagicCasterPos);             \
    g_MagicCasterPos.pad = g_BattleModels[g_MagicCaster].rootRot.vy;                                                   \
    rotation.vx = 0;                                                                                                   \
    rotation.vy = g_MagicCasterPos.pad;                                                                                \
    rotation.vz = 0;                                                                                                   \
    RotMatrix(&rotation, &matrix);                                                                                     \
    ApplyMatrixLV(&matrix, &g_MagicForward, &g_MagicCasterFront)

#endif
