//! PSYQ=3.3 CC1=2.6.3
#include "knights_attack.h"

extern KnightRingDesc g_MagicRingDesc6A;
extern KnightRingDesc g_MagicRingDesc6B;
extern KnightTrail g_MagicTrail6;
extern KnightTurnWork* g_MagicKnight6Work;

void MagicSpawnSlashRing6(s32 actor) {
    SVECTOR pos;

    MagicGetBoneLocalPos(actor, g_BattleModels[actor].boneIndices[0], &pos);
    MagicSpawnSlashRing(&g_MagicRingDesc6A, &pos);
    MagicSpawnSlashRing(&g_MagicRingDesc6B, &pos);
}

// The result is never set, but the type is visible in the code.
s32 MagicUpdateKnight6(void) {
    KnightEffect* effect = CURRENT_EFFECT;
    KnightSkeleton* skel = effect->skel;
    s32 frame;
    s32 ease;

    if (effect->frame != 0) {
        MagicDrawKnight(skel);
    } else {
        MagicSpawnKnightModel(skel, 48, &g_MagicTrail6);
    }
    if (!g_BattlePaused) {
        if (effect->frame == 14) {
            MagicSpawnImpactFromBone(skel);
            MagicAnimationRegister(g_MagicTargets, 0, 0, MagicSpawnSlashRing6);
            BattleEffectRegister(MagicStepRamp);
            MagicQueueKnightDamage();
        }
        frame = effect->frame;
        if (frame < 7) {
            if (frame == 0) {
                skel->rot.vy = 0x900;
            }
        } else if ((frame -= 7) < 27) {
            if (frame == 0) {
                skel->scale = 0x1000;
                skel->depthCue = 0;
            }
        } else if ((frame -= 27) < 14) {
            ease = MagicEaseZero((frame << 12) / 14, -0x1FF);
            skel->scale = LERP(0x1000, 0x10, ease);
            skel->depthCue = ease;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
        ease = MagicEaseZero((effect->frame << 12) / 48, 0x1C0);
        g_MagicKnight6Work->v.vx = 0x100;
        g_MagicKnight6Work->v.vy = 0x100;
        g_MagicKnight6Work->v.vz = 0;
        RotMatrixYXZ(&g_MagicKnight6Work->v, &g_MagicKnight6Work->mat);
        g_MagicKnight6Work->v.vx = g_MagicKnight6Work->v.vy = 0;
        g_MagicKnight6Work->v.vz = LERP(-2000, 12000, ease);
        ApplyMatrixSV(&g_MagicKnight6Work->mat, &g_MagicKnight6Work->v, &g_MagicKnight6Work->v);
        skel->pos.vx = g_MagicKnight6Work->v.vx - 1500;
        skel->pos.vy = g_MagicKnight6Work->v.vy;
        skel->pos.vz = g_MagicKnight6Work->v.vz + 10000;
        MagicStepKnightSkeleton(skel);
        effect->frame++;
    }
}
