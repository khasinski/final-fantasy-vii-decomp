//! PSYQ=3.3 CC1=2.6.3
#include "knights_attack.h"

extern KnightRingDesc g_MagicRingDesc4;
extern KnightTrail g_MagicTrail4;
extern KnightTurnWork* g_MagicKnight4Work;
extern s32 g_MagicKnight4Radius;
extern s32 g_MagicKnight4Angle;

void MagicSpawnSlashRing4(s32 actor) {
    SVECTOR pos;

    MagicGetBoneLocalPos(actor, g_BattleModels[actor].boneIndices[0], &pos);
    MagicSpawnSlashRing(&g_MagicRingDesc4, &pos);
}

// The result is never set, but the type is visible in the code.
s32 MagicUpdateKnight4(void) {
    KnightEffect* effect = CURRENT_EFFECT;
    KnightSkeleton* skel = effect->skel;
    s32 frame;
    s32 ease;

    if (effect->frame != 0) {
        MagicDrawKnight(skel);
    } else {
        MagicSpawnKnightModel(skel, 84, &g_MagicTrail4);
    }
    if (!g_BattlePaused) {
        if (effect->frame == 52) {
            MagicSpawnImpactFromBone(skel);
            MagicAnimationRegister(g_MagicTargets, 0, 0, MagicSpawnSlashRing4);
            BattleEffectRegister(MagicStepRamp);
            MagicQueueKnightDamage();
        }
        frame = effect->frame;
        if (frame < 24) {
            if (frame == 0) {
                skel->facing = 1;
                skel->rot.vx = 0;
                skel->rot.vy = -1000;
                skel->rot.vz = 10000;
            }
            ease = MagicEaseZero((frame << 12) / 24, -0x3D0);
            g_MagicKnight4Radius = 3000;
            g_MagicKnight4Angle = LERP(0, -0x800, ease);
            skel->scale = ease;
            skel->depthCue = 0x1000 - ease;
        } else if ((frame -= 24) < 6) {
            if (frame == 0) {
                skel->scale = 0x1000;
                skel->depthCue = 0;
            }
            g_MagicKnight4Angle = -0x800;
            g_MagicKnight4Radius = 3000;
        } else if ((frame -= 6) < 54) {
            if (frame == 0) {
                skel->facing = 2;
                skel->rot.vx = 0 - skel->pos.vx;
                skel->rot.vy = -1000 - skel->pos.vy;
                skel->rot.vz = 10000 - skel->pos.vz;
            }
            ease = MagicEaseZero((frame << 12) / 54, -0x3D0);
            g_MagicKnight4Angle = -0x800;
            g_MagicKnight4Radius = LERP(3000, -12000, ease);
            if (frame > 24) {
                ease = MagicEaseZero(((frame - 24) << 12) / 30, -0x1FF); // never used
            }
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
        g_MagicKnight4Work->v.vx = 0;
        g_MagicKnight4Work->v.vy = -0x480;
        g_MagicKnight4Work->v.vz = 0;
        RotMatrixYXZ(&g_MagicKnight4Work->v, &g_MagicKnight4Work->mat);
        g_MagicKnight4Work->v.vx = (rcos(g_MagicKnight4Angle) * g_MagicKnight4Radius) >> 12;
        g_MagicKnight4Work->v.vy = (rsin(g_MagicKnight4Angle) * g_MagicKnight4Radius) >> 12;
        g_MagicKnight4Work->v.vz = 0;
        ApplyMatrixSV(&g_MagicKnight4Work->mat, &g_MagicKnight4Work->v, &g_MagicKnight4Work->v);
        skel->pos.vx = g_MagicKnight4Work->v.vx;
        skel->pos.vy = g_MagicKnight4Work->v.vy - 1000;
        skel->pos.vz = g_MagicKnight4Work->v.vz + 10000;
        MagicStepKnightSkeleton(skel);
        effect->frame++;
    }
}
