//! PSYQ=3.3 CC1=2.6.3
#include "knights.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    s16 pad04[8];
    KnightModel* knight;
    s16 pad18[4];
} KnightEffect;

typedef struct {
    SVECTOR rot;
    VECTOR scale;
    MATRIX mat;
} KnightOrbitWork;

extern KnightEffect g_BattleEffectSlots[];
extern KnightTrailDesc g_MagicFirstTrail;
extern KnightOrbitWork* g_MagicOrbitWork;
extern s32 g_MagicOrbitRadius;
extern s32 g_MagicOrbitAngle;

void MagicStepRamp(void);
void MagicSpawnImpactFromBone(KnightModel* knight);
void MagicTriggerSlashRingA(void);

// The first knight comes on an ellipse, cuts and leaves.
void MagicUpdateFirstKnight(void) {
    KnightEffect* effect = CURRENT_EFFECT;
    KnightModel* knight = effect->knight;
    s32 frame;
    s32 ease;

    if (effect->frame != 0) {
        MagicDrawKnight(knight);
    } else {
        MagicSpawnSwordTrail(knight, 86, &g_MagicFirstTrail);
    }
    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 50) {
        MagicSpawnImpactFromBone(knight);
        BattleEffectRegister(MagicTriggerSlashRingA);
        BattleEffectRegister(MagicStepRamp);
        MagicQueueKnightDamage();
    }
    frame = effect->frame;
    if (frame < 30) {
        if (frame == 0) {
            knight->aim = KNIGHT_AIM_POINT;
            knight->rot.vx = 0;
            knight->rot.vy = -500;
            knight->rot.vz = 10000;
        }
        ease = MagicEaseZero((frame << 12) / 30, -0x3D0);
        g_MagicOrbitRadius = 3000;
        g_MagicOrbitAngle = (ease * 0x800) >> 12;
        knight->scale = ease;
        knight->fade = 0x1000 - ease;
        g_MagicOrbitWork->scale.vy = 0x1000;
        knight->tilt.vx = knight->tilt.vz = ((ease * -0x400) >> 12) + 0x400;
    } else if ((frame -= 30) < 26) {
        if (frame == 0) {
            knight->scale = 0x1000;
            knight->fade = 0;
            knight->tilt.vx = knight->tilt.vz = 0;
        }
        g_MagicOrbitAngle = 0x800;
        g_MagicOrbitRadius = 3000;
        g_MagicOrbitWork->scale.vy = 0x1000;
    } else if ((frame -= 26) < 30) {
        if (frame == 0) {
            knight->aim = KNIGHT_AIM_DIRECTION;
            knight->rot.vx = -knight->pos.vx;
            knight->rot.vy = -500 - knight->pos.vy;
            knight->rot.vz = 10000 - knight->pos.vz;
        }
        ease = MagicEaseZero((frame << 12) / 30, -0x1E0);
        g_MagicOrbitAngle = ((ease * 0x800) >> 12) + 0x800;
        g_MagicOrbitRadius = ((ease * 7000) >> 12) + 3000;
        knight->scale = ((ease * -0x1000) >> 12) + 0x1000;
        knight->fade = ease;
        g_MagicOrbitWork->scale.vy = 0x400;
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    g_MagicOrbitWork->rot.vx = -0x300;
    g_MagicOrbitWork->rot.vy = -0x280;
    g_MagicOrbitWork->rot.vz = -0x100;
    RotMatrixYXZ(&g_MagicOrbitWork->rot, &g_MagicOrbitWork->mat);
    g_MagicOrbitWork->scale.vx = g_MagicOrbitWork->scale.vz = 0x1000;
    ScaleMatrix(&g_MagicOrbitWork->mat, &g_MagicOrbitWork->scale);
    g_MagicOrbitWork->rot.vx = (rcos(g_MagicOrbitAngle) * g_MagicOrbitRadius) >> 12;
    g_MagicOrbitWork->rot.vy = (rsin(g_MagicOrbitAngle) * g_MagicOrbitRadius) >> 12;
    g_MagicOrbitWork->rot.vz = 0;
    ApplyMatrixSV(&g_MagicOrbitWork->mat, &g_MagicOrbitWork->rot, &knight->pos);
    knight->pos.vx += 0;
    knight->pos.vy -= 500;
    knight->pos.vz += 10000;
    MagicStepKnightSkeleton(knight);
    effect->frame++;
}
