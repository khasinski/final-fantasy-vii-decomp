//! PSYQ=3.3 CC1=2.6.3
#include "knights_attack.h"

extern KnightRingDesc g_MagicRingDesc5;
extern KnightTrail g_MagicTrail5;

void MagicSpawnSlashRing5(s32 actor) {
    SVECTOR pos;

    MagicGetBoneLocalPos(actor, g_BattleModels[actor].boneIndices[0], &pos);
    MagicSpawnSlashRing(&g_MagicRingDesc5, &pos);
}

// The result is never set, but the type is visible in the code.
s32 MagicUpdateKnight5(void) {
    KnightEffect* effect = CURRENT_EFFECT;
    KnightSkeleton* skel = effect->skel;
    s32 frame;
    s32 t;
    s32 ease;

    if (effect->frame != 0) {
        MagicDrawKnight(skel);
    } else {
        MagicSpawnKnightModel(skel, 56, &g_MagicTrail5);
    }
    if (!g_BattlePaused) {
        if (effect->frame == 35) {
            MagicSpawnImpactFromBone(skel);
            MagicAnimationRegister(g_MagicTargets, 0, 0, MagicSpawnSlashRing5);
            BattleEffectRegister(MagicStepRamp);
            MagicQueueKnightDamage();
        }
        frame = effect->frame;
        if (frame < 15) {
            if (frame == 0) {
                skel->rot.vy = 0x800;
            }
            t = (frame << 12) / 15;
            skel->scale = MagicEaseZero(t, -0x1FF);
            skel->depthCue = 0x1000 - t;
            ease = MagicEaseZero(t, 0x1FF);
            skel->pos.vx = 2000;
            skel->pos.vy = LERP(5000, 0, ease);
            skel->pos.vz = 8000;
        } else if ((frame -= 15) < 41) {
            ease = MagicEaseZero((frame << 12) / 41, -0x1FF);
            skel->pos.vx = LERP(2000, -1000, ease);
            skel->pos.vy = LERP(0, -2000, ease);
            skel->pos.vz = LERP(8000, 20000, ease);
            if (frame < 26) {
                if (frame == 0) {
                    skel->scale = 0x1000;
                    skel->depthCue = 0;
                }
            } else {
                t = frame - 26;
                ease = MagicEaseZero((t << 12) / 15, -0x1FF);
                skel->scale = LERP(0x1000, 0, ease);
                skel->depthCue = ease;
            }
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
        MagicStepKnightSkeleton(skel);
        effect->frame++;
    }
}
