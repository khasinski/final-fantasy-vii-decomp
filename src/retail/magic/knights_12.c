//! PSYQ=3.3 CC1=2.6.3
#include "knights_attack.h"

extern KnightRingDesc g_MagicRingDesc12A;
extern KnightRingDesc g_MagicRingDesc12B;
extern SVECTOR g_MagicKnight12Orbit;
extern KnightTrail g_MagicTrail12;
extern KnightOrbitWork* g_MagicKnight12Work;

void MagicSpawnSlashRing12(s32 actor) {
    SVECTOR pos;

    MagicGetBoneLocalPos(actor, g_BattleModels[actor].boneIndices[0], &pos);
    MagicSpawnSlashRing(&g_MagicRingDesc12A, &pos);
    MagicSpawnSlashRing(&g_MagicRingDesc12B, &pos);
}

// The result is never set, but the type is visible in the code.
s32 MagicUpdateKnight12(void) {
    KnightEffect* effect = CURRENT_EFFECT;
    KnightSkeleton* skel = effect->skel;
    s32 frame;
    s32 t;
    s32 ease;
    s32 angle;
    s32 radius;

    if (effect->frame != 0) {
        MagicDrawKnight(skel);
    } else {
        MagicSpawnKnightModel(skel, 71, &g_MagicTrail12);
    }
    if (!g_BattlePaused) {
        if (effect->frame == 56) {
            MagicSpawnImpactFromBone(skel);
            MagicAnimationRegister(g_MagicTargets, 0, 0, MagicSpawnSlashRing12);
            BattleEffectRegister(MagicStepRamp);
            MagicQueueKnightDamage();
        }
        frame = effect->frame;
        if (frame < 30) {
            if (frame == 0) {
                skel->facing = 1;
                skel->rot.vx = 0;
                skel->rot.vy = 0;
                skel->rot.vz = 15000;
            }
            t = (frame << 12) / 30;
            ease = MagicEaseZero(t, -0x2F0);
            angle = LERP(0, 0x800, ease);
            radius = 5000;
            skel->tilt.vx = skel->tilt.vz = LERP(0x400, 0, ease);
            ease = MagicEaseZero(t, -0x2F0);
            skel->scale = LERP(8, 0x1000, ease);
            skel->depthCue = 0x1000 - ease;
        } else if ((frame -= 30) < 11) {
            if (frame == 0) {
                skel->facing = 2;
                skel->scale = 0x1000;
                skel->tilt.vx = skel->tilt.vz = 0;
                skel->depthCue = 0;
                skel->rot.vx = 0 - skel->pos.vx;
                skel->rot.vy = 0 - skel->pos.vy;
                skel->rot.vz = 15000 - skel->pos.vz;
            }
            angle = 0x800;
            radius = 5000;
        } else if ((frame -= 11) < 30) {
            t = (frame << 12) / 30;
            ease = MagicEaseZero(t, -0x3F0);
            angle = 0x800;
            radius = LERP(5000, -10000, ease);
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
        RotMatrixYXZ(&g_MagicKnight12Orbit, &g_MagicKnight12Work->mat);
        g_MagicKnight12Work->v.vx = (rcos(angle) * radius) >> 12;
        g_MagicKnight12Work->v.vy = (rsin(angle) * radius) >> 12;
        g_MagicKnight12Work->v.vz = 0;
        g_MagicKnight12Work->scale.vx = g_MagicKnight12Work->scale.vz = 0x1000;
        g_MagicKnight12Work->scale.vy = 0x800;
        ScaleMatrix(&g_MagicKnight12Work->mat, &g_MagicKnight12Work->scale);
        ApplyMatrixSV(&g_MagicKnight12Work->mat, &g_MagicKnight12Work->v, &g_MagicKnight12Work->v);
        skel->pos.vx = g_MagicKnight12Work->v.vx;
        skel->pos.vy = g_MagicKnight12Work->v.vy;
        skel->pos.vz = g_MagicKnight12Work->v.vz + 15000;
        MagicStepKnightSkeleton(skel);
        effect->frame++;
    }
}
