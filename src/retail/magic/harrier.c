//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define SHOT_FRAMES 8 // to the target
#define STREAM_COUNT 3
#define SHOOT_FRAMES 15 // also the frame of the impact
#define MUZZLE_FRAMES 20
#define BURST_START 5
#define SMOKE_START 16
#define SMOKE_END 19
#define ATTACK_FRAMES 40

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the target is
    s16 pad14[3];
    s16 kind;
    s16 target;
    s16 pad1E;
} MagicShotEffect;

extern MagicShotEffect g_BattleEffectSlots[];
extern MATRIX g_MagicShotBasis; // towards the target
extern s32 g_MagicMuzzleFrameCount; // of its animation
extern SpriteRenderDesc g_MagicMuzzle;
extern SVECTOR g_MagicMuzzleRotation;
extern VECTOR g_MagicMuzzleScale;
extern SpriteRenderDesc g_MagicBurst;
extern SpriteAnim* g_MagicBurstFrames[3];
extern s16 g_MagicBurstScales[3];
extern VECTOR g_MagicShotScale;
extern ModelRenderDesc g_MagicShot;
extern SVECTOR g_MagicShotRotation;
extern s32 g_MagicShotCore[];
extern s32 g_MagicShotGlow[];

void MulMatrix0(MATRIX* a, MATRIX* b, MATRIX* out);

extern s16 g_MagicBurstAngle;
extern u8 g_BattleHitActor;
extern u_long g_MagicTexture[];

void MagicDrawMuzzle(void) {
    MATRIX matrix;
    MagicShotEffect* effect = CURRENT_EFFECT;

    RotMatrixYXZ(&g_MagicMuzzleRotation, &matrix);
    MulMatrix0(&g_MagicShotBasis, &matrix, &matrix);
    ScaleMatrix(&matrix, &g_MagicMuzzleScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    g_MagicMuzzle.frameIndex = effect->frame % g_MagicMuzzleFrameCount;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicMuzzle, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame == MUZZLE_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// The bursts at the target: kinds 1 and 2 while the shots hit, then kind 0, which drifts away.
void MagicDrawBurst(void) {
    MagicShotEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, g_MagicBurstScales[effect->kind], 0);
    g_MagicBurst.frames = g_MagicBurstFrames[effect->kind];
    g_MagicBurst.frameIndex = effect->frame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicBurst, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->kind == 0) {
            effect->pos.vx += effect->velocity.vx;
            effect->pos.vy += effect->velocity.vy;
            effect->pos.vz += effect->velocity.vz;
        }
        if (++effect->frame >= g_MagicBurstFrames[effect->kind]->frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawShot(void) {
    MATRIX matrix;
    MATRIX view; // unused: left over, MagicDrawShard in dia.c keeps the matrix with the camera in it
    MagicShotEffect* effect = CURRENT_EFFECT;

    RotMatrix(&g_MagicShotRotation, &matrix);
    MulMatrix0(&g_MagicShotBasis, &matrix, &matrix);
    ScaleMatrix(&matrix, &g_MagicShotScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    SetFarColor(0, 0, 0);
    g_MagicShot.model = g_MagicShotCore;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicShot, g_cDb->ot, 12, g_MagicPrimBuffer);
    g_MagicShot.model = g_MagicShotGlow;
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicShot, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        if (++effect->frame == SHOT_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Three spinning streams of shots fly to the target, which bursts into sparks and smoke.
void MagicUpdateShots(void) {
    MagicShotEffect* effect = CURRENT_EFFECT;
    MagicShotEffect* child;
    SVECTOR unused; // the original reserves this space
    SVECTOR offset;
    SVECTOR velocity;
    SVECTOR muzzle;
    MATRIX unused2; // the original reserves this space
    s32 flag;
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        muzzle.vx = 0;
        muzzle.vy = 0;
        muzzle.vz = 200;
        g_MagicShotBasis.t[0] = effect->pos.vx;
        g_MagicShotBasis.t[1] = effect->pos.vy;
        g_MagicShotBasis.t[2] = effect->pos.vz;
        SetRotMatrix(&g_MagicShotBasis);
        SetTransMatrix(&g_MagicShotBasis);
        RotTransSV(&muzzle, &effect->pos, &flag);
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawMuzzle)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
    }
    if (effect->frame < SHOOT_FRAMES) {
        g_MagicShotBasis.t[0] = effect->pos.vx;
        g_MagicShotBasis.t[1] = effect->pos.vy;
        g_MagicShotBasis.t[2] = effect->pos.vz;
        SetRotMatrix(&g_MagicShotBasis);
        SetTransMatrix(&g_MagicShotBasis);
        velocity.vx = (effect->velocity.vx - effect->pos.vx) / SHOT_FRAMES;
        velocity.vy = (effect->velocity.vy - effect->pos.vy) / SHOT_FRAMES;
        velocity.vz = (effect->velocity.vz - effect->pos.vz) / SHOT_FRAMES;
        for (i = 0; i < STREAM_COUNT; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawShot)];
            offset.vx = rcos((effect->frame << 9) + i * (0x1000 / STREAM_COUNT)) >> 5;
            offset.vy = rsin((effect->frame << 9) + i * (0x1000 / STREAM_COUNT)) >> 5;
            offset.vz = rand() % 100 - 50;
            RotTransSV(&offset, &child->pos, &flag);
            child->velocity.vx = velocity.vx;
            child->velocity.vy = velocity.vy;
            child->velocity.vz = velocity.vz;
        }
    }
    if (effect->frame >= BURST_START && effect->frame < SHOOT_FRAMES) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBurst)];
        BattleGetPartPosition(effect->target, g_BattleModels[g_BattleHitActor].boneIndices[0], &child->pos);
        child->pos.vx += rand() % 800 - 400;
        child->pos.vy += rand() % 800 - 400;
        child->pos.vz += rand() % 800 - 400;
        child->kind = 1;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBurst)];
        BattleGetPartPosition(effect->target, g_BattleModels[effect->target].boneIndices[0], &child->pos);
        child->pos.vx += rand() % 800 - 400;
        child->pos.vy += rand() % 800 - 400;
        child->pos.vz += rand() % 800 - 400;
        child->kind = 2;
    }
    if (effect->frame >= SMOKE_START && effect->frame < SMOKE_END) {
        for (i = 0; i < 2; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBurst)];
            BattleGetPartPosition(effect->target, g_BattleModels[effect->target].boneIndices[0], &child->pos);
            child->pos.vx += rand() % 800 - 400;
            child->pos.vy += rand() % 800 - 400;
            child->pos.vz += rand() % 800 - 400;
            g_MagicBurstAngle = rand() % 4096;
            child->velocity.vx = rcos(g_MagicBurstAngle) * 50 >> 12;
            child->velocity.vz = rsin(g_MagicBurstAngle) * 50 >> 12;
            child->velocity.vy = -rand() % 100;
            child->kind = 0;
        }
    }
    if (effect->frame == SHOOT_FRAMES) {
        BattleQueueTargetImpact(effect->target);
    }
    if (++effect->frame == ATTACK_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicSpawnShots(s32 target, s32 caster) {
    SVECTOR direction;
    MagicShotEffect* effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateShots)];

    BattleGetPartPosition(caster, g_BattleModels[caster].boneIndices[6], &effect->pos);
    BattleGetPartPosition(target, g_BattleModels[target].boneIndices[0], &effect->velocity);
    effect->target = target;
    direction.vx = (effect->velocity.vx - effect->pos.vx) / SHOT_FRAMES;
    direction.vy = (effect->velocity.vy - effect->pos.vy) / SHOT_FRAMES;
    direction.vz = (effect->velocity.vz - effect->pos.vz) / SHOT_FRAMES;
    BattleMatrixFromDirection(&direction, &g_MagicShotBasis);
}

void MagicStart(s32 targets, s32 caster) {
    BattleEffectRegister(MagicFlipPage);
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targets, caster, 4, MagicSpawnShots);
    BattlePlaySoundAtActor(0x65, caster, AKAO_PAN_CENTER);
}
