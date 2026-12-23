//! PSYQ=3.3 CC1=2.6.3
#include "knights.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    KnightRingDesc* desc;
    s16 pad10[8];
} KnightRingEffect;

extern KnightRingEffect g_BattleEffectSlots[];
extern KnightRingDesc g_MagicRingDescA;

void MagicDrawSlashRing(void) {
    KnightRingEffect* effect = CURRENT_EFFECT;
    KnightRingDesc* desc = effect->desc;
    s32 t = (effect->frame << 12) / desc->duration;
    s32 e;
    s32 s;

    e = MagicEaseZero(t, desc->rotYWeight);
    g_MagicRingWork->rot.vz = 0;
    g_MagicRingWork->rot.vx = 0;
    g_MagicRingWork->rot.vy = (desc->rotYEnd * e) >> 12;
    RotMatrixYXZ(&g_MagicRingWork->rot, &g_MagicRingWork->mat);
    RotMatrixYXZ(&desc->baseRot, &g_MagicRingWork->baseMat);
    MulMatrix2(&g_MagicRingWork->baseMat, &g_MagicRingWork->mat);
    g_MagicRingWork->mat.t[0] = effect->pos.vx;
    g_MagicRingWork->mat.t[1] = effect->pos.vy;
    g_MagicRingWork->mat.t[2] = effect->pos.vz;

    e = MagicEaseZero(t, desc->scaleWeight);
    s = desc->scaleStart + (((desc->scaleEnd - desc->scaleStart) * e) >> 12);
    g_MagicRingWork->scale.vx = g_MagicRingWork->scale.vy = g_MagicRingWork->scale.vz = s;
    ScaleMatrix(&g_MagicRingWork->mat, &g_MagicRingWork->scale);

    g_MagicRingRender.color = MagicEaseZero(t, desc->colorWeight);
    CompMatrix(&g_MagicView, &g_MagicRingWork->mat, &g_MagicRingWork->mat);
    SetRotMatrix(&g_MagicRingWork->mat);
    SetTransMatrix(&g_MagicRingWork->mat);
    g_MagicRingRender.model = desc->model;
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicRingRender, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        if (++effect->frame >= desc->duration) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicSpawnSlashRing(KnightRingDesc* desc, SVECTOR* pos) {
    KnightRingEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSlashRing)];

    effect->pos.vx = pos->vx;
    effect->pos.vy = pos->vy;
    effect->pos.vz = pos->vz;
    effect->desc = desc;
}

void MagicSpawnSlashRingA(s32 actor) {
    MagicSpawnSlashRing(&g_MagicRingDescA, &g_MagicTargetPos[actor]);
}

void MagicTriggerSlashRingA(void) {
    KnightRingEffect* effect = CURRENT_EFFECT;
    s32 i;

    if (!g_BattlePaused) {
        if (effect->frame == 0) {
            for (i = 0; i < 10; i++) {
                if ((g_MagicTargets >> i) & 1) {
                    MagicGetBoneLocalPos(i, g_BattleModels[i].boneIndices[0], &g_MagicTargetPos[i]);
                }
            }
        }
        MagicAnimationRegister(g_MagicTargets, 0, 0, MagicSpawnSlashRingA);
        if (++effect->frame > 0) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
