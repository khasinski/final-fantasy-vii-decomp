//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity;
    s16 pad14;
    s16 kind;
    s16 pad18[3];
    s16 caster;
} MagicShotEffect;

extern MagicShotEffect g_BattleEffectSlots[];
extern MagicShotEffect g_BattleDetachedSlots[];
extern s16 g_MagicShotLevel;
extern VECTOR g_MagicShotScale;
extern ModelRenderDesc g_MagicShot;
extern SpriteRenderDesc g_MagicShotGlow;
extern SVECTOR g_MagicShotRotation;
extern SpriteRenderDesc g_MagicSpark;
extern s16 g_MagicShotAngle;
extern MATRIX g_MagicBurstBasis;
extern s16 g_MagicTargets;
extern s32 g_MagicShotModel1[];
extern s32 g_MagicShotModel2[];
extern s32 g_MagicShotModel3[];

void MulMatrix0(MATRIX* a, MATRIX* b, MATRIX* out);
void BattleSpawnFloatingIconAt(SVECTOR* pos, s32 icon, s32 depthBias);
void MagicDrawDebris(void);
void MagicDrawShard(void);
void MagicDrawBurst(void);
void MagicDrawHalo(void);
void MagicDrawBall(void);
void MagicDrawRing(void);
void MagicDrawPlume(void);
void MagicDrawFlare(void);
void MagicDrawDrift(void);

// The shot flies to the targets. It throws up debris while it is above the ground.
void MagicDrawShot(void) {
    MATRIX matrix;
    MATRIX view;
    SVECTOR offset;
    s32 flag;
    MagicShotEffect* effect = CURRENT_EFFECT;
    MagicShotEffect* child;

    RotMatrixYXZ(&g_MagicShotRotation, &matrix);
    MulMatrix0(&g_MagicBurstBasis, &matrix, &matrix);
    ScaleMatrix(&matrix, &g_MagicShotScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicShot.color = g_MagicShotLevel << 4;
    g_MagicShot.model = g_MagicShotModel1;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicShot, g_cDb->ot, 12, g_MagicPrimBuffer);
    g_MagicShot.model = g_MagicShotModel2;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicShot, g_cDb->ot, 12, g_MagicPrimBuffer);
    g_MagicShot.model = g_MagicShotModel3;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicShot, g_cDb->ot, 12, g_MagicPrimBuffer);
    BattleSetBillboardMatrix(&effect->pos, 0x4000, 0);
    g_MagicShotGlow.color.r = g_MagicShotGlow.color.g = g_MagicShotGlow.color.b = g_MagicShotLevel * 20;
    g_MagicShotGlow.frameIndex = effect->frame % 2;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicShotGlow, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        g_MagicBurstBasis.t[0] = effect->pos.vx;
        g_MagicBurstBasis.t[1] = effect->pos.vy;
        g_MagicBurstBasis.t[2] = effect->pos.vz;
        SetRotMatrix(&g_MagicBurstBasis);
        SetTransMatrix(&g_MagicBurstBasis);
        g_MagicShotAngle = rand() % 4096;
        offset.vx = rcos(g_MagicShotAngle) * 1200 >> 12;
        offset.vy = rsin(g_MagicShotAngle) * 1200 >> 12;
        offset.vz = 0;
        RotTransSV(&offset, &offset, &flag);
        BattleSpawnFloatingIconAt(&offset, 0x44, 0);
        if (!(effect->frame & 1)) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawHalo)];
            child->pos.vx = effect->pos.vx;
            child->pos.vy = effect->pos.vy;
            child->pos.vz = effect->pos.vz;
        }
        if (effect->pos.vy < 0) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDebris)];
            child->pos.vx = effect->pos.vx;
            child->pos.vz = effect->pos.vz;
            child->pos.vy = 0;
            g_MagicShotAngle = rand() % 4096;
            child->velocity.vx = rcos(g_MagicShotAngle) * 120 >> 12;
            child->velocity.vz = rsin(g_MagicShotAngle) * 120 >> 12;
            child->velocity.vy = -rand() % 300 - 50;
            child->kind = rand() % 7;
            if ((s16)(effect->frame % 3) == 0) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawShard)];
                child->pos.vx = effect->pos.vx + rand() % 4000 - 2000;
                child->pos.vz = effect->pos.vz + rand() % 4000 - 2000;
                child->pos.vy = 0;
                child->kind = rand() % 4;
            }
        }
        if (effect->frame >= 13) {
            g_MagicShotLevel--;
        }
        if (++effect->frame == 20) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Closes in on the ball while the energy gathers.
void MagicDrawSpark(void) {
    SVECTOR pos;
    s32 flag;
    MagicShotEffect* effect = CURRENT_EFFECT;

    g_MagicBurstBasis.t[0] = effect->pos.vx;
    g_MagicBurstBasis.t[1] = effect->pos.vy;
    g_MagicBurstBasis.t[2] = effect->pos.vz;
    SetRotMatrix(&g_MagicBurstBasis);
    SetTransMatrix(&g_MagicBurstBasis);
    RotTransSV(&effect->velocity, &pos, &flag);
    BattleSetBillboardMatrix(&pos, 0x2000, 0);
    g_MagicSpark.frameIndex = effect->frame % 2;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSpark, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->velocity.vx += -effect->velocity.vx / 4;
        effect->velocity.vy += -effect->velocity.vy / 4;
        effect->velocity.vz -= 200;
        if (++effect->frame == 10) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Gather the energy, fire on frame 20, hit the targets on frame 40 and shake the camera until the end.
void MagicUpdateHado(void) {
    MagicShotEffect* effect = CURRENT_EFFECT;
    MagicShotEffect* child;
    SVECTOR offset;
    SVECTOR rotation;
    MATRIX matrix;
    s32 flag;
    s16 angle;
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBurst)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBall)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRing)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        BattlePlaySoundAtActor(0x18B, effect->caster, 0x40);
    }
    if (effect->frame < 16) {
        for (i = 0; i < 4; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpark)];
            child->pos.vx = effect->pos.vx;
            child->pos.vy = effect->pos.vy;
            child->pos.vz = effect->pos.vz;
            angle = rand() % 4096;
            child->velocity.vx = rcos(angle) * 2000 >> 12;
            child->velocity.vy = rsin(angle) * 2000 >> 12;
            child->velocity.vz = 2000;
        }
    }
    if (effect->frame == 20) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPlume)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawShot)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        child->velocity.vx = effect->velocity.vx;
        child->velocity.vy = effect->velocity.vy;
        child->velocity.vz = effect->velocity.vz;
        BattlePlaySoundAtActor(0x176, effect->caster, 0x40);
        if (effect->frame == 20) {
            BattleEffectRegister(MagicDrawFlare);
        }
    }
    if (effect->frame == 54) {
        BattleFixedPointRampUpdateInit(0, 16);
    }
    if (effect->frame >= 37 && effect->frame < 44) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((g_MagicTargets >> i) & 1) {
                child = &g_BattleDetachedSlots[BattleDetachedRegister(MagicDrawDrift)];
                BattleGetPartPosition(i, g_BattleModels[i].boneIndices[0], &child->pos);
                offset.vy = 100;
                offset.vx = offset.vz = 0;
                rotation.vx = rand() % 4096;
                rotation.vz = rand() % 4096;
                rotation.vy = 0;
                RotMatrixYXZ(&rotation, &matrix);
                matrix.t[0] = matrix.t[1] = matrix.t[2] = 0;
                SetRotMatrix(&matrix);
                SetTransMatrix(&matrix);
                RotTransSV(&offset, &child->velocity, &flag);
            }
        }
    }
    if (effect->frame == 40) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((g_MagicTargets >> i) & 1) {
                BattleQueueTargetImpact(i);
            }
        }
        BattlePlaySoundAtActor(0xFA, -1, 0x40);
    }
    if (effect->frame >= 21) {
        g_BattleCameraTarget.vy += 16 - effect->frame % 2 * 32;
    }
    if (++effect->frame == 70) {
        effect->startFrame = EFFECT_DONE;
    }
}
