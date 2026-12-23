//! PSYQ=3.3 CC1=2.6.3
#include "tifa_target.h"

extern VECTOR g_MagicUpDir;
extern VECTOR g_MagicTargetToCaster;
extern VECTOR g_MagicTargetToCasterDir;
extern VECTOR g_MagicTargetBody;
extern VECTOR g_MagicTargetBodyDir;
extern VECTOR g_MagicThrowAxis;
extern u16 g_BattleSennkokuTargetMask;
extern u16 g_BattleSennkokuCandidateMask;

s32 MagicGetRotationAxis(VECTOR* from, VECTOR* to, VECTOR* axis);
void MagicRotateAboutAxis(s32 angle, MATRIX* matrix, VECTOR* axis);

// The point between Tifa's arms where she holds the target.
#define UPDATE_HOLD_POS(point)                                                                                         \
    (point).vx = 0;                                                                                                    \
    (point).vy = 0;                                                                                                    \
    (point).vz = -100;                                                                                                 \
    MagicTransformPoint(&g_BattleModels[g_MagicCaster].boneTransforms[32].m, &(point), &g_MagicTifaChargePos);         \
    BattleGetPartPosition(g_MagicCaster, 28, &(point));                                                                \
    g_MagicTifaChargePos.vx += ((point).vx - g_MagicTifaChargePos.vx) / 4;                                             \
    g_MagicTifaChargePos.vy += ((point).vy - g_MagicTifaChargePos.vy) / 4;                                             \
    g_MagicTifaChargePos.vz += ((point).vz - g_MagicTifaChargePos.vz) / 4

// Meteodrive: turns the target about its feet while its head follows Tifa's arms.
void MagicTifaThrowTarget(void) {
    SVECTOR point;
    SVECTOR rotated;
    SVECTOR pos;
    MATRIX mat;
    MATRIX unused; // The original stack frame reserves a further 32 bytes.
    TifaTargetEffect* effect;
    s32 i;  // also the angle: the original has both in one variable
    s32 id; // also the side Tifa stands on

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    if (effect->frame == 0) {
        SAVE_TARGET(effect->target);
        g_BattleModels[effect->target].rootRot.vy = g_BattleModels[effect->target].defaultRotY;
        LIFT_TARGET(effect->target, i)
    } else {
        if (effect->frame == 1) {
            UPDATE_HOLD_POS(point);
            BattleGetPartPosition(effect->target, g_BattleModels[effect->target].boneIndices[10], &g_MagicTargetHead);
            g_MagicUpDir.vx = 0;
            g_MagicUpDir.vy = 0x1000;
            g_MagicUpDir.vz = 0;
            g_MagicTargetBody.vx = 0;
            g_MagicTargetBody.vy = g_MagicTargetHead.vy - g_MagicTargetHome.vy;
            g_MagicTargetBody.vz = g_MagicTargetHead.vz - g_MagicTargetHome.vz;
            if (g_MagicTargetBody.vz == 0) {
                g_MagicTargetBody.vz = -1;
            }
            VectorNormal(&g_MagicTargetBody, &g_MagicTargetBodyDir);
            i = MagicGetRotationAxis(&g_MagicTargetBodyDir, &g_MagicUpDir, &g_MagicThrowAxis);
            g_MagicTargetToCaster.vx = g_BattleModels[g_MagicCaster].rootTrans.vx - g_MagicTargetHome.vx;
            g_MagicTargetToCaster.vy = g_BattleModels[g_MagicCaster].rootTrans.vy;
            g_MagicTargetToCaster.vz = g_BattleModels[g_MagicCaster].rootTrans.vz - g_MagicTargetHome.vz;
            VectorNormal(&g_MagicTargetToCaster, &g_MagicTargetToCasterDir);
            id = g_MagicTargetToCaster.vy * g_MagicTargetBody.vy + g_MagicTargetToCaster.vz * g_MagicTargetBody.vz;
            if (id <= 0) {
                g_MagicTargetMove.pad = 1;
                g_MagicThrowAxis.vx = -g_MagicThrowAxis.vx;
                g_MagicThrowAxis.vy = -g_MagicThrowAxis.vy;
                g_MagicThrowAxis.vz = -g_MagicThrowAxis.vz;
                i = 0x1000 - i;
            } else {
                g_MagicTargetMove.pad = 0;
            }
            effect->rotStep = i / 14;
        }
        g_BattleSennkokuTargetMask = g_MagicTargetHead.vx;
        g_BattleSennkokuCandidateMask = g_BattleModels[effect->target].rootTrans.vx;
        UPDATE_HOLD_POS(point);
        g_MagicTargetMove.vx = g_MagicTifaChargePos.vx - g_MagicTargetHead.vx;
        g_MagicTargetMove.vy = g_MagicTifaChargePos.vy - g_MagicTargetHead.vy;
        g_MagicTargetMove.vz = g_MagicTifaChargePos.vz - g_MagicTargetHead.vz;
        if (effect->frame < 15) {
            g_BattleModels[effect->target].rootRot.vx += effect->rotStep;
        }
        MagicRotateAboutAxis(g_BattleModels[effect->target].rootRot.vx, &mat, &g_MagicThrowAxis);
        point.vx = g_MagicTargetHead.vx - g_MagicTargetHome.vx;
        point.vy = g_MagicTargetHead.vy - g_MagicTargetHome.vy;
        point.vz = g_MagicTargetHead.vz - g_MagicTargetHome.vz;
        ApplyMatrixSV(&mat, &point, &rotated);
        pos.vx = g_MagicTargetHome.vx + point.vx - rotated.vx + g_MagicTargetMove.vx;
        pos.vy = g_MagicTargetHome.vy + point.vy - rotated.vy + g_MagicTargetMove.vy;
        pos.vz = g_MagicTargetHome.vz + point.vz - rotated.vz + g_MagicTargetMove.vz;
        g_BattleModels[effect->target].rootTrans = pos;
        MOVE_LINKED_MODELS(effect->target, i)
        if (effect->frame >= 47) {
            RESTORE_MODEL(effect->target, g_MagicTargetFlags)
            effect->startFrame = EFFECT_DONE;
            RESTORE_LINKED_MODELS(i, id)
        }
    }
    effect->frame++;
}
