//! PSYQ=3.3 CC1=2.6.3
#include "knights.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 index;
    s16 frame;
    SVECTOR pos;
    s16 angle;
    s16 speed;
    s16 height;
    s16 pad12[5];
    s16 specialFlags;
    s16 pad1E;
} KnightTargetEffect;

typedef struct {
    SVECTOR rot; // also the position of the root bone
    VECTOR scale;
    MATRIX mat;
} KnightShadowWork;

extern KnightTargetEffect g_BattleEffectSlots[];
extern KnightTargetEffect* g_MagicFallingTargets[];
extern MATRIX g_MagicCasterPlace;
extern s16 g_MagicFollowers; // targets that move with another one
extern u8 g_MagicLeaders[];
extern ModelRenderDesc g_MagicShadow;
extern KnightShadowWork* g_MagicShadowWork;

void BattleGetMatrixPosition(MATRIX* m, SVECTOR* pos);

// A target sinks with the ground, falls and floats until the last knight is gone.
void MagicUpdateFallingTarget(void) {
    KnightTargetEffect* effect = CURRENT_EFFECT;
    BattleModel* model = &g_BattleModels[effect->index];
    KnightTargetEffect* leader;
    s32 frame;
    s32 angle;
    s32 height;
    s32 dx;
    s32 dz;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        effect->pos = model->rootTrans;
        effect->specialFlags = model->specialFlags;
        model->specialFlags |= BATTLE_MODEL_NO_SHADOW;
        BattleGetMatrixPosition(&model->boneTransforms[model->boneIndices[0]].m, &g_MagicShadowWork->rot);
        effect->height = effect->pos.vy - g_MagicShadowWork->rot.vy;
    }
    if (!((g_MagicFollowers >> effect->index) & 1)) {
        angle = effect->angle;
        height = effect->height;
    } else {
        leader = g_MagicFallingTargets[g_MagicLeaders[effect->index]];
        angle = leader->angle;
        height = leader->height;
    }
    frame = effect->frame;
    if (frame < 39) {
        dx = model->rootTrans.vx - g_MagicCasterPlace.t[0];
        dz = model->rootTrans.vz - g_MagicCasterPlace.t[2];
        model->rootTrans.vy = effect->pos.vy + MagicGetGroundHeight(SquareRoot0(dx * dx + dz * dz) / 48);
        if (!(effect->specialFlags & BATTLE_MODEL_NO_SHADOW)) {
            g_MagicShadowWork->rot.vx = g_MagicShadowWork->rot.vy = g_MagicShadowWork->rot.vz = 0;
            RotMatrixYXZ(&g_MagicShadowWork->rot, &g_MagicShadowWork->mat);
            if (model->shadowOffsetZ == -1) {
                g_MagicShadowWork->mat.t[0] = g_MagicShadowWork->mat.t[1] = -effect->pos.vy;
                g_MagicShadowWork->mat.t[2] = 0;
            } else {
                g_MagicShadowWork->mat.t[0] = model->boneTransforms[0].trans.vx;
                g_MagicShadowWork->mat.t[1] = -effect->pos.vy;
                g_MagicShadowWork->mat.t[2] = model->boneTransforms[0].trans.vz + model->shadowOffsetZ;
            }
            g_MagicShadowWork->scale.vx = model->shadowScaleX;
            g_MagicShadowWork->scale.vy = 0;
            g_MagicShadowWork->scale.vz = model->shadowScaleZ;
            ScaleMatrix(&g_MagicShadowWork->mat, &g_MagicShadowWork->scale);
            CompMatrix(&model->stageMatrix, &g_MagicShadowWork->mat, &g_MagicShadowWork->mat);
            SetRotMatrix(&g_MagicShadowWork->mat);
            SetTransMatrix(&g_MagicShadowWork->mat);
            BattleAddDrawModePrim(&g_cDb->ot[0xFFF], 0x20);
            g_BattlePrim = BattleModelAddPrims(&g_MagicShadow, &g_cDb->ot[0xFFF], 0, g_BattlePrim);
            BattleAddDrawModePrim(&g_cDb->ot[0xFFF], 0x40);
        }
    } else if ((frame -= 39) < 30) {
        if (frame == 0) {
            effect->speed = 0;
        }
        model->rootTrans.vy += effect->speed;
        if (model->rootTrans.vy > 25000) {
            model->rootTrans.vy = 25000;
        }
        effect->speed += 50;
    } else if ((frame -= 30) < 955) {
        model->rootTrans.vy = height + ((rsin(angle + frame * 128) * 50) >> 12);
    } else if ((frame -= 955) < 75) {
        if (frame == 0) {
            model->rootTrans.vy = height;
            model->specialFlags |= BATTLE_MODEL_HIDDEN;
        }
    } else {
        model->rootTrans = effect->pos;
        model->specialFlags = (model->specialFlags & ~(BATTLE_MODEL_NO_SHADOW | BATTLE_MODEL_HIDDEN)) |
                              (effect->specialFlags & (BATTLE_MODEL_NO_SHADOW | BATTLE_MODEL_HIDDEN));
        effect->index = EFFECT_DONE;
        return;
    }
    effect->frame++;
}

void MagicSpawnFallingTarget(s32 index) {
    KnightTargetEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateFallingTarget)];

    effect->index = index;
    effect->angle = rand() & 0xFFF;
    g_MagicFallingTargets[index] = effect;
}

void MagicRelativeMatrix(MATRIX* base, MATRIX* target, MATRIX* out) {
    out->t[0] = target->t[0] - base->t[0];
    out->t[1] = target->t[1] - base->t[1];
    out->t[2] = target->t[2] - base->t[2];
    TransposeMatrix(base, out);
    ApplyMatrixLV(out, (VECTOR*)out->t, (VECTOR*)out->t);
    MulMatrix2(target, out);
}
