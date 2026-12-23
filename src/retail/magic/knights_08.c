//! PSYQ=3.3 CC1=2.6.3
#include "knights_attack.h"

extern KnightRingDesc g_MagicRingDesc8;
extern KnightTrail g_MagicTrail8A;
extern KnightTrail g_MagicTrail8B;
extern SVECTOR g_MagicKnight8Path;
extern KnightOrbitWork* g_MagicKnight8Work;

void MagicSpawnSlashRing8(s32 actor) {
    MagicSpawnSlashRing(&g_MagicRingDesc8, &g_MagicTargetPos[actor]);
}

void MagicTriggerSlashRing8(void) {
    KnightEffect* effect = CURRENT_EFFECT;
    s32 i;

    if (!g_BattlePaused) {
        if (effect->frame == 0) {
            for (i = 0; i < 10; i++) {
                if ((g_MagicTargets >> i) & 1) {
                    MagicGetBoneLocalPos(i, g_BattleModels[i].boneIndices[0], &g_MagicTargetPos[i]);
                }
            }
        }
        MagicAnimationRegister(g_MagicTargets, 0, 0, MagicSpawnSlashRing8);
        if (++effect->frame > 0) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// The result is never set, but the type is visible in the code.
s32 MagicUpdateKnight8(void) {
    KnightEffect* effect = CURRENT_EFFECT;
    KnightSkeleton* skel = effect->skel;
    s32 frame;
    s32 t;
    s32 ease;
    s32 dist;

    if (effect->frame != 0) {
        MagicDrawKnight(skel);
    } else {
        skel->flags |= 1;
    }
    if (effect->frame == 5) {
        MagicSpawnKnightModel(skel, 46, &g_MagicTrail8A);
        MagicSpawnKnightModel(skel, 46, &g_MagicTrail8B);
    }
    if (!g_BattlePaused) {
        if (effect->frame == 26) {
            MagicSpawnImpactFromBone(skel);
            BattleEffectRegister(MagicTriggerSlashRing8);
            BattleEffectRegister(MagicStepRamp);
            MagicQueueKnightDamage();
        }
        frame = effect->frame;
        if (frame < 37) {
            t = (frame << 12) / 37;
            ease = MagicEaseZero(t, -0x3D0);
            dist = LERP(10000, -5000, ease);
            if (frame < 12) {
                if (frame == 0) {
                    skel->rot.vx = 0x200;
                }
                ease = MagicEaseZero((frame << 12) / 12, -0x1FF);
                skel->scale = ease;
                skel->depthCue = 0x1000 - ease;
            } else if ((frame -= 12) < 25) {
                if (frame == 0) {
                    skel->scale = 0x1000;
                    skel->depthCue = 0;
                }
            }
        } else if ((frame -= 37) < 14) {
            t = (frame << 12) / 14;
            ease = MagicEaseZero(t, -0x1FF);
            skel->scale = LERP(0x1000, 0, ease);
            skel->depthCue = ease;
            ease = MagicEaseZero(t, 0x3FF);
            dist = LERP(-5000, -15000, ease);
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
        RotMatrixYXZ(&g_MagicKnight8Path, &g_MagicKnight8Work->mat);
        g_MagicKnight8Work->v.vx = 0;
        g_MagicKnight8Work->v.vy = 0;
        g_MagicKnight8Work->v.vz = dist;
        ApplyMatrixSV(&g_MagicKnight8Work->mat, &g_MagicKnight8Work->v, &g_MagicKnight8Work->v);
        skel->pos.vx = g_MagicKnight8Work->v.vx;
        skel->pos.vy = g_MagicKnight8Work->v.vy - 500;
        skel->pos.vz = g_MagicKnight8Work->v.vz + 10000;
        MagicStepKnightSkeleton(skel);
        effect->frame++;
    }
}
