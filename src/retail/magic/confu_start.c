//! PSYQ=3.3 CC1=2.6.3

#include "confu.h"

void MagicStartDoll(void) {
    MagicHopEffect* effect;
    SVECTOR head;
    SVECTOR rotation;
    MATRIX matrix;
    SVECTOR unused; // the original reserves this space
    s32 count;
    s32 i;

    for (i = 0, count = 0; i < 10; i++) {
        if ((1 << i) & g_MagicTargets) {
            count++;
            if (count == 1) {
                g_MagicTarget = i;
            }
        }
    }
    effect = (MagicHopEffect*)&g_BattleEffectSlots[g_BattleEffectCursor];
    effect->startFrame = EFFECT_DONE;
    effect = (MagicHopEffect*)&g_BattleEffectSlots[BattleEffectRegister(MagicUpdateDoll)];
    BattleGetPartPosition(g_MagicCaster, g_BattleModels[g_MagicCaster].boneIndices[0], &effect->pos);
    BattleGetPartPosition(g_MagicCaster, g_BattleModels[g_MagicCaster].boneIndices[10], &head);
    effect->pos.vy = head.vy - 0x460;
    effect->angle = g_BattleModels[g_MagicCaster].rootRot.vy;
    effect->radius = 0x460;
    effect->rise = 42;
    effect->state = HOP_APPEAR;
    effect->timer = 99;
    BattleGetPartPosition(g_MagicTarget, g_BattleModels[g_MagicTarget].boneIndices[10], &g_MagicTargetHead);
    if (g_MagicTargetHead.vy >= 0) {
        g_MagicTargetHead.vy = -100;
    }
    if (g_MagicCaster != g_MagicTarget) {
        g_MagicHopDirection.vx = g_MagicTargetHead.vx - effect->pos.vx;
        g_MagicHopDirection.vy = 0;
        g_MagicHopDirection.vz = g_MagicTargetHead.vz - effect->pos.vz;
        VectorNormal(&g_MagicHopDirection, &g_MagicHopDirection);
    } else {
        rotation.vx = 0;
        rotation.vy = effect->angle;
        rotation.vz = 0;
        RotMatrix(&rotation, &matrix);
        ApplyMatrixLV(&matrix, &g_MagicForward, &g_MagicHopDirection);
    }
    g_MagicHopSpeed = 90;
    rotation.vx = 0;
    rotation.vy = effect->angle;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    ApplyMatrixLV(&matrix, &g_MagicSide, &g_MagicSide);
}

void MagicStartVariant(s32 targetMask, s32 caster, s32 variant) {
    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)].startFrame;
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    if (variant != 0) {
        BattleEffectRegister(MagicStartDoll);
    } else {
        BattleEffectRegister(MagicStartStars);
    }
    g_MagicTargets = targetMask;
    g_MagicCaster = caster;
}
