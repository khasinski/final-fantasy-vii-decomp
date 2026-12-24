//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define BLOW_FRAME 15 // the fist lands
#define BLOW_END 60
#define BURST_FRAMES 15
#define RING_COUNT 3
#define RING_INTERVAL 3
#define RING_FRAMES 10
#define THROWN_FRAMES 20
#define SMOKE_SPAWN_FRAMES 5

// The blow throws up a burst, smoke and three rings one behind the other. A target that it kills flies away.
typedef struct {
    s16 startFrame; // of the trail of rings: how many there are
    s16 frame;
    SVECTOR pos;
    SVECTOR rotation; // of the thrown target: its velocity
    SVECTOR offset;   // from its root to its middle
    s16 scale;
    s16 pad1E;
} MagicBlowEffect;

extern MagicBlowEffect g_BattleEffectSlots[];
extern s32 g_MagicTarget;
extern SVECTOR g_MagicTargetRoot;
extern u8 g_MagicTargetFlags;
extern MATRIX g_MagicView;

// Scratchpad work area
typedef struct {
    VECTOR scale;
    MATRIX matrix;
} MagicWork;

typedef struct {
    SVECTOR rotation;
    VECTOR scale;
    MATRIX matrix;
} MagicSmokeWork;

extern ModelRenderDesc g_MagicBurst;
extern MagicWork* g_MagicBurstWork;
extern ModelRenderDesc g_MagicRing;
extern MagicWork* g_MagicRingWork;
extern SpriteRenderDesc g_MagicSmoke;
extern MagicSmokeWork* g_MagicSmokeWork;
extern SpriteAnim g_MagicSmokeFrames;

#define SMOKE_RATE 0x200 // a frame, in 1/256

// Scratchpad work area
typedef struct {
    SVECTOR offset;
    MATRIX matrix;
} MagicThrownWork;

extern ModelRenderDesc g_MagicShadow;
extern MATRIX g_MagicShadowMatrix;
extern MagicThrownWork* g_MagicThrownWork;

void BattleModelDeactivate(u8 actor);

extern s32 g_MagicCaster;
extern MATRIX g_MagicMatrix;
extern SVECTOR* g_MagicCasterPos;
extern s16 g_BattleKilledTargetMask;

void MagicDrawBurst(void) {
    MagicBlowEffect* effect = CURRENT_EFFECT;
    s32 size;

    if (effect->frame >= 0) {
        if (effect->frame >= BURST_FRAMES) {
            effect->startFrame = EFFECT_DONE;
            return;
        }
        g_MagicBurst.color = (effect->frame << 12) / BURST_FRAMES;
    }
    if (effect->frame < BURST_FRAMES) {
        size = (((effect->frame << 12) / BURST_FRAMES) << 9) >> 12;
    }
    RotMatrixYXZ(&effect->rotation, &g_MagicBurstWork->matrix);
    g_MagicBurstWork->matrix.t[0] = effect->pos.vx;
    g_MagicBurstWork->matrix.t[1] = effect->pos.vy;
    g_MagicBurstWork->matrix.t[2] = effect->pos.vz;
    g_MagicBurstWork->scale.vx = g_MagicBurstWork->scale.vy = g_MagicBurstWork->scale.vz = size;
    ScaleMatrix(&g_MagicBurstWork->matrix, &g_MagicBurstWork->scale);
    CompMatrix(&g_MagicView, &g_MagicBurstWork->matrix, &g_MagicBurstWork->matrix);
    SetRotMatrix(&g_MagicBurstWork->matrix);
    SetTransMatrix(&g_MagicBurstWork->matrix);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBurst, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        effect->rotation.vz += 32;
    }
}

void MagicDrawRing(void) {
    MagicBlowEffect* effect = CURRENT_EFFECT;
    s32 size;
    s32 level;
    s32 i;

    if (effect->frame >= 0) {
        if (effect->frame >= RING_FRAMES) {
            effect->startFrame = EFFECT_DONE;
            return;
        }
        // `level` is set again below, but the original has this value in its register.
        g_MagicRing.color = level = (effect->frame << 12) / RING_FRAMES;
    }
    if (effect->frame < RING_FRAMES) {
        level = (effect->frame << 12) / RING_FRAMES;
        for (i = 0; i < 2; i++) {
            level = rsin(level / 4);
        }
        size = (effect->scale * level) >> 12;
    }
    RotMatrixYXZ(&effect->rotation, &g_MagicRingWork->matrix);
    g_MagicRingWork->matrix.t[0] = effect->pos.vx;
    g_MagicRingWork->matrix.t[1] = effect->pos.vy;
    g_MagicRingWork->matrix.t[2] = effect->pos.vz;
    g_MagicRingWork->scale.vx = g_MagicRingWork->scale.vy = g_MagicRingWork->scale.vz = size;
    ScaleMatrix(&g_MagicRingWork->matrix, &g_MagicRingWork->scale);
    CompMatrix(&g_MagicView, &g_MagicRingWork->matrix, &g_MagicRingWork->matrix);
    SetRotMatrix(&g_MagicRingWork->matrix);
    SetTransMatrix(&g_MagicRingWork->matrix);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicRing, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

// Three rings in a row, one every third frame.
void MagicUpdateRings(void) {
    MagicBlowEffect* effect = CURRENT_EFFECT;
    MagicBlowEffect* child;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame % RING_INTERVAL == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawRing)];
        child->pos.vx = 0;
        child->pos.vy = -500;
        child->pos.vz = -(effect->startFrame * 300) - 500;
        child->rotation.vx = child->rotation.vy = child->rotation.vz = 0;
        child->scale = 0x200;
        if (++effect->startFrame >= RING_COUNT) {
            effect->startFrame = EFFECT_DONE;
        }
    }
    effect->frame++;
}

void MagicDrawSmoke(void) {
    MagicBlowEffect* effect = CURRENT_EFFECT;

    g_MagicSmokeWork->rotation.vx = effect->rotation.vx;
    g_MagicSmokeWork->rotation.vy = 0;
    g_MagicSmokeWork->rotation.vz = 0;
    RotMatrixYXZ(&g_MagicSmokeWork->rotation, &g_MagicSmokeWork->matrix);
    RotMatrixZ(effect->rotation.vz, &g_MagicSmokeWork->matrix);
    g_MagicSmokeWork->matrix.t[0] = effect->pos.vx;
    g_MagicSmokeWork->matrix.t[1] = effect->pos.vy;
    g_MagicSmokeWork->matrix.t[2] = effect->pos.vz;
    g_MagicSmokeWork->scale.vx = g_MagicSmokeWork->scale.vy = g_MagicSmokeWork->scale.vz = effect->scale;
    ScaleMatrix(&g_MagicSmokeWork->matrix, &g_MagicSmokeWork->scale);
    CompMatrix(&g_MagicView, &g_MagicSmokeWork->matrix, &g_MagicSmokeWork->matrix);
    SetRotMatrix(&g_MagicSmokeWork->matrix);
    SetTransMatrix(&g_MagicSmokeWork->matrix);
    g_MagicSmoke.frameIndex = effect->frame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSmoke, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (++effect->frame >= (u8)g_MagicSmokeFrames.frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicSpawnSmoke(void) {
    MagicBlowEffect* effect = CURRENT_EFFECT;
    MagicBlowEffect* child;
    s32 angle;
    s32 count;

    if (!g_BattlePaused) {
        for (count = ((effect->frame * SMOKE_RATE) & 0xFF) + SMOKE_RATE; count >= 0x100; count -= 0x100) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSmoke)];
            angle = rand() & 0xFFF;
            child->pos.vx = (rsin(angle) * 100) >> 12;
            child->pos.vy = ((rcos(angle) * 100) >> 12) - 500;
            child->pos.vz = -500;
            child->rotation.vx = rand() % 128 - 0x240;
            child->rotation.vy = 0;
            child->rotation.vz = angle;
            child->scale = 0x2000;
        }
        if (++effect->frame >= SMOKE_SPAWN_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// The dead target turns over about its middle, shrinks and is gone in the end.
void MagicUpdateThrown(void) {
    MagicBlowEffect* effect = CURRENT_EFFECT;

    if (!g_BattlePaused) {
        if (++effect->frame >= THROWN_FRAMES) {
            g_BattleModels[g_MagicTarget].scale = effect->scale;
            g_BattleModels[g_MagicTarget].rootTrans = g_MagicTargetRoot;
            g_BattleModels[g_MagicTarget].rootRot.vz = 0;
            g_BattleModels[g_MagicTarget].specialFlags = g_MagicTargetFlags;
            BattleModelDeactivate(g_MagicTarget);
            effect->startFrame = EFFECT_DONE;
            return;
        }
        effect->pos.vx += effect->rotation.vx;
        effect->pos.vy += effect->rotation.vy;
        effect->pos.vz += effect->rotation.vz;
        effect->rotation.vy += 30;
        g_BattleModels[g_MagicTarget].rootRot.vz += 0x200;
    }
    g_MagicThrownWork->offset.vx = effect->offset.vx;
    g_MagicThrownWork->offset.vy = effect->offset.vy;
    g_MagicThrownWork->offset.vz = effect->offset.vz;
    RotMatrixYXZ(&g_BattleModels[g_MagicTarget].rootRot, &g_MagicThrownWork->matrix);
    ApplyMatrixSV(&g_MagicThrownWork->matrix, &g_MagicThrownWork->offset, &g_MagicThrownWork->offset);
    g_BattleModels[g_MagicTarget].rootTrans.vx =
        effect->pos.vx - g_MagicThrownWork->offset.vx + effect->offset.vx;
    g_BattleModels[g_MagicTarget].rootTrans.vy =
        effect->pos.vy - g_MagicThrownWork->offset.vy + effect->offset.vy;
    g_BattleModels[g_MagicTarget].rootTrans.vz =
        effect->pos.vz - g_MagicThrownWork->offset.vz + effect->offset.vz;
    g_BattleModels[g_MagicTarget].scale = effect->scale + -effect->scale * effect->frame / THROWN_FRAMES;
    g_MagicShadowMatrix.m[0][0] =
        (g_BattleModels[g_MagicTarget].shadowScaleX * g_BattleModels[g_MagicTarget].scale) >> 12;
    g_MagicShadowMatrix.m[2][2] =
        (g_BattleModels[g_MagicTarget].shadowScaleZ * g_BattleModels[g_MagicTarget].scale) >> 12;
    g_MagicShadowMatrix.t[0] = effect->pos.vx;
    g_MagicShadowMatrix.t[1] = 0;
    g_MagicShadowMatrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &g_MagicShadowMatrix, &g_MagicThrownWork->matrix);
    SetRotMatrix(&g_MagicThrownWork->matrix);
    SetTransMatrix(&g_MagicThrownWork->matrix);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicShadow, g_cDb->otShadow, 0, g_MagicPrimBuffer);
}

// Starts the parts of the blow, and throws the target away if it is dead.
void MagicUpdateBlow(void) {
    MagicBlowEffect* effect = CURRENT_EFFECT;
    MagicBlowEffect* child;
    SVECTOR center;

    CompMatrix(&g_BattleWorldView.m, &g_MagicMatrix, &g_MagicView);
    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == BLOW_FRAME) {
        // The root has the layout of a BattleModelSub. Reached as rootRot of the BattleModel, it gives other code.
        RotMatrixYXZ(&((BattleModelSub*)&g_BattleModels[g_MagicCaster].stageMatrix)->rot, &g_MagicMatrix);
        BattleGetPartPosition(g_MagicCaster, g_BattleModels[g_MagicCaster].boneIndices[0], g_MagicCasterPos);
        g_MagicMatrix.t[0] = g_MagicCasterPos->vx;
        g_MagicMatrix.t[1] = 0;
        g_MagicMatrix.t[2] = g_MagicCasterPos->vz;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBurst)];
        child->pos.vx = 0;
        child->pos.vy = -500;
        child->pos.vz = -500;
        child->rotation.vx = child->rotation.vy = child->rotation.vz = 0;
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(g_MagicCasterPos), 0x163);
    }
    if (effect->frame == BLOW_FRAME) {
        BattleEffectRegister(MagicSpawnSmoke);
    }
    if (effect->frame == BLOW_FRAME) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateRings)];
        child->startFrame = 0;
    }
    if (effect->frame == BLOW_FRAME) {
        if ((g_BattleKilledTargetMask >> g_MagicTarget) & 1) {
            BattleGetPartPosition(g_MagicTarget, g_BattleModels[g_MagicTarget].boneIndices[0], &center);
            g_MagicTargetRoot = g_BattleModels[g_MagicTarget].rootTrans;
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateThrown)];
            child->pos = g_BattleModels[g_MagicTarget].rootTrans;
            child->rotation.vx = -(rsin(g_BattleModels[g_MagicCaster].rootRot.vy) * 500) >> 12;
            child->rotation.vy = -500;
            child->rotation.vz = -(rcos(g_BattleModels[g_MagicCaster].rootRot.vy) * 500) >> 12;
            child->offset.vx = (rsin(g_BattleModels[g_MagicTarget].rootRot.vy) *
                (center.vx - g_BattleModels[g_MagicTarget].rootTrans.vx)) >> 12;
            child->offset.vy = center.vy - g_BattleModels[g_MagicTarget].rootTrans.vy;
            child->offset.vz = (rcos(g_BattleModels[g_MagicTarget].rootRot.vy) *
                (center.vz - g_BattleModels[g_MagicTarget].rootTrans.vz)) >> 12;
            child->scale = g_BattleModels[g_MagicTarget].scale;
            g_MagicTargetFlags = g_BattleModels[g_MagicTarget].specialFlags;
            g_BattleModels[g_MagicTarget].specialFlags |= BATTLE_MODEL_NO_SHADOW;
        } else {
            BattleQueueTargetImpact(g_MagicTarget);
        }
    }
    if (effect->frame == BLOW_END) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicAttachTarget(s32 target, s32 caster) {
    g_MagicTarget = target;
    g_MagicCaster = caster;
    BattleEffectRegister(MagicUpdateBlow);
}
