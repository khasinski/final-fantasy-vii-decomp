//! PSYQ=3.3 CC1=2.6.3
#include "knights_attack.h"

extern KnightRingDesc g_MagicRingDesc10;
extern SVECTOR g_MagicKnight10Orbit;
extern KnightTrailDesc g_MagicTrail10A;
extern KnightTrailDesc g_MagicTrail10B;
extern KnightOrbitWork* g_MagicKnight10Work;

void MagicSpawnSlashRing10(s32 actor) {
    SVECTOR pos;

    MagicGetBoneLocalPos(actor, g_BattleModels[actor].boneIndices[0], &pos);
    MagicSpawnSlashRing(&g_MagicRingDesc10, &pos);
}

// The result is never set, but the type is visible in the code.
s32 MagicUpdateKnight10(void) {
    KnightEffect* effect = CURRENT_EFFECT;
    KnightModel* knight = effect->knight;
    s32 frame;
    s32 t;
    s32 ease;
    s32 angle;
    s32 radius;

    if (effect->frame != 0) {
        MagicDrawKnight(knight);
    } else {
        MagicSpawnSwordTrail(knight, 76, &g_MagicTrail10A);
        MagicSpawnSwordTrail(knight, 76, &g_MagicTrail10B);
    }
    if (!g_BattlePaused) {
        if (effect->frame == 51) {
            MagicSpawnImpactFromBone(knight);
            MagicAnimationRegister(g_MagicTargets, 0, 0, MagicSpawnSlashRing10);
            BattleEffectRegister(MagicStepRamp);
            MagicQueueKnightDamage();
        }
        frame = effect->frame;
        if (frame < 25) {
            if (frame == 0) {
                knight->rot.vx = -0x400;
                knight->rot.vy = 0;
                knight->rot.vz = 0x800;
            }
            t = (frame << 12) / 25;
            ease = MagicEaseCamera(t, 0x2F0);
            angle = LERP(0x200, 0x800, ease);
            radius = LERP(5000, 4000, ease);
            ease = MagicEaseCamera(t, -0x1FF);
            knight->scale = LERP(8, 0x1000, ease);
            knight->fade = 0x1000 - ease;
        } else if ((frame -= 25) < 10) {
            if (frame == 0) {
                knight->scale = 0x1000;
                knight->fade = 0;
            }
            angle = 0x800;
            radius = 4000;
            ease = MagicEaseCamera((frame << 12) / 10, 0x2FF);
            knight->rot.vx = LERP(-0x400, -0x800, ease);
        } else if ((frame -= 10) < 41) {
            if (frame == 0) {
                knight->rot.vx = -0x800;
            }
            t = (frame << 12) / 41;
            ease = MagicEaseCamera(t, -0x2F0);
            angle = 0x800;
            radius = LERP(4000, -10000, ease);
            if (frame > 26) {
                ease = MagicEaseCamera(((frame - 26) << 12) / 15, -0x1FF);
                knight->scale = LERP(0x1000, 8, ease);
                knight->fade = ease;
            }
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
        RotMatrixYXZ(&g_MagicKnight10Orbit, &g_MagicKnight10Work->mat);
        g_MagicKnight10Work->v.vx = (rcos(angle) * radius) >> 12;
        g_MagicKnight10Work->v.vy = (rsin(angle) * radius) >> 12;
        g_MagicKnight10Work->v.vz = 0;
        g_MagicKnight10Work->scale.vx = g_MagicKnight10Work->scale.vz = 0x1000;
        g_MagicKnight10Work->scale.vy = 0x1000;
        ScaleMatrix(&g_MagicKnight10Work->mat, &g_MagicKnight10Work->scale);
        ApplyMatrixSV(&g_MagicKnight10Work->mat, &g_MagicKnight10Work->v, &g_MagicKnight10Work->v);
        knight->pos.vx = g_MagicKnight10Work->v.vx;
        knight->pos.vy = g_MagicKnight10Work->v.vy;
        knight->pos.vz = g_MagicKnight10Work->v.vz + 10000;
        MagicStepKnightSkeleton(knight);
        effect->frame++;
    }
}
