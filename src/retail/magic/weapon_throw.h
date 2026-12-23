#ifndef RETAIL_MAGIC_WEAPON_THROW_H
#define RETAIL_MAGIC_WEAPON_THROW_H

#include "effect.h"

// Weapons that are thrown at one target (wpba, wpbi, wpcu, wpea, wpke, wpsi).
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;      // pad: how far along the arc, or how fast it bounces off
    SVECTOR velocity; // pad: how much further along the arc in one frame
    s16 angle;
    s16 spin;
    s16 angleZ;
    s16 spinZ;
    s16 trail; // which one it draws, only in wpsi
    s16 pad1E;
} MagicThrowEffect;

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])
#define THROW_MODEL ((ModelRenderDesc*)0x1F800000)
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

// Places the weapon, "ahead" of its position along its own axis, and starts its description.
#define SET_THROW_MODEL(matrix, offset, ahead)                                                                         \
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);                                                                \
    SetRotMatrix(&matrix);                                                                                             \
    offset.vx = 0;                                                                                                     \
    offset.vy = 0;                                                                                                     \
    offset.vz = ahead;                                                                                                 \
    ApplyMatrixLV(&matrix, &offset, &offset);                                                                          \
    matrix.t[0] += offset.vx;                                                                                          \
    matrix.t[1] += offset.vy;                                                                                          \
    matrix.t[2] += offset.vz;                                                                                          \
    SetTransMatrix(&matrix);                                                                                           \
    THROW_MODEL->model = g_MagicWeaponResource;                                                                        \
    THROW_MODEL->flags = MODEL_DEPTH_CUE;                                                                              \
    THROW_MODEL->uvOffset = 0;                                                                                         \
    THROW_MODEL->color = 0;                                                                                            \
    THROW_MODEL->tpage = 0;                                                                                            \
    THROW_MODEL->clut = 0

// Draws the weapon, which fades from the frame "start" on.
#define DRAW_THROW_MODEL(effect, start, rate)                                                                          \
    if (effect->frame >= start) {                                                                                      \
        THROW_MODEL->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;                                                       \
        THROW_MODEL->color = (effect->frame - start) * rate;                                                           \
    }                                                                                                                  \
    SetFarColor(0, 0, 0);                                                                                              \
    g_MagicPrimBuffer = BattleModelAddPrims(THROW_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);                            \
    if (effect->frame >= THROW_FRAMES) {                                                                               \
        effect->startFrame = EFFECT_DONE;                                                                              \
    }

#define MOVE_THROW(effect)                                                                                             \
    effect->pos.vx += effect->velocity.vx;                                                                             \
    effect->pos.vy += effect->velocity.vy;                                                                             \
    effect->pos.vz += effect->velocity.vz

// Starts the weapon at the caster; it needs "frames" to the target.
#define LAUNCH_THROW(weapon, speed, draw, frames)                                                                      \
    g_MagicThrowDirection.vx = g_MagicTargetPos.vx - g_MagicCasterPos.vx;                                              \
    g_MagicThrowDirection.vy = g_MagicTargetPos.vy - g_MagicCasterPos.vy;                                              \
    g_MagicThrowDirection.vz = g_MagicTargetPos.vz - g_MagicCasterPos.vz;                                              \
    speed = SquareRoot0(VectorNormal(&g_MagicThrowDirection, &g_MagicThrowDirection)) / frames;                        \
    weapon = &g_BattleEffectSlots[BattleEffectRegister(draw)];                                                         \
    weapon->pos = g_MagicCasterPos

#define SET_THROW_VELOCITY(weapon, speed)                                                                              \
    weapon->velocity.vx = (speed * g_MagicThrowDirection.vx) >> 12;                                                    \
    weapon->velocity.vy = (speed * g_MagicThrowDirection.vy) >> 12;                                                    \
    weapon->velocity.vz = (speed * g_MagicThrowDirection.vz) >> 12

// Hits the target at the frame "hit" and ends with the weapon.
#define UPDATE_THROW_HIT(effect, hit, sound)                                                                           \
    if (effect->frame == hit) {                                                                                        \
        BattleQueueTargetImpact(g_MagicFirstTarget);                                                                   \
        BattleAkaoCommand(0x20, BattlePositionToStereoPan(&g_MagicTargetPos), sound);                                  \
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
