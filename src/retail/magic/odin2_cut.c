//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR rotation;
    MATRIX* matrix;
    s16 pad18[2];
    s16 scale;
    s16 pad1E;
} MagicOdinEffect;

extern MagicOdinEffect g_BattleEffectSlots[];
extern void* g_BattlePrim;
extern MATRIX g_MagicView;
// Scratchpad work area
typedef struct {
    SVECTOR vector;
    MATRIX matrix;
} MagicCutWork;

#define CUT_FRAMES 15
#define ODIN_SWORD_BONE 18

extern s16 g_BattleHitTargetMask;
extern SVECTOR g_BattleCameraPos;
extern MagicCutWork* g_MagicCutWork;
extern SVECTOR g_MagicCutTarget;
extern SVECTOR g_MagicCutEye;
extern u8 g_MagicTargetFlags[]; // BattleModel.specialFlags of those cut
extern s32 g_MagicTargets;
extern s16 g_MagicCutLength;
extern SpriteAnim g_MagicGlintFrames;
extern SpriteRenderDesc g_MagicGlint;
extern s16 g_MagicGlintBones[6];
extern ModelRenderDesc g_MagicGhost;
extern MATRIX* g_MagicGhostView; // in the scratchpad
extern MATRIX g_MagicGhostMatrices[9];

SVECTOR* ApplyMatrixSV(MATRIX* matrix, SVECTOR* in, SVECTOR* out);
void BattleComputeRelativeMatrix(MATRIX* view, MATRIX* m, MATRIX* out);
void MagicUpdateHalves(void);

// One target after another: looks at it from the side, and cuts it or not.
void MagicCutTargets(void) {
    MagicOdinEffect* effect = CURRENT_EFFECT;
    MagicOdinEffect* child;
    s32 step;

    if (g_BattlePaused) {
        return;
    }
    step = effect->frame % CUT_FRAMES;
    if (step == 0) {
        while (!((g_MagicTargets >> effect->startFrame) & 1)) {
            effect->startFrame++;
        }
        if ((g_BattleHitTargetMask >> effect->startFrame) & 1) {
            g_MagicTargetFlags[effect->startFrame] = g_BattleModels[effect->startFrame].specialFlags;
            g_BattleModels[effect->startFrame].specialFlags |= 0x10;
            BattleAkaoCommand(0x20, 0x40, 0x1A3);
        } else {
            BattleQueueTargetImpact(effect->startFrame);
        }
        BattleGetPartPosition(effect->startFrame, g_BattleModels[effect->startFrame].boneIndices[0], &g_MagicCutTarget);
        g_MagicCutWork->vector.vx = rand() % 1024 - 512;
        g_MagicCutWork->vector.vy = 0x400;
        g_MagicCutWork->vector.vz = -(rand() & 0x7FF);
        RotMatrixYXZ(&g_MagicCutWork->vector, &g_MagicCutWork->matrix);
        g_MagicCutWork->vector.vx = g_BattleModels[effect->startFrame].collisionRadius * 20;
        g_MagicCutWork->vector.vy = 0;
        g_MagicCutWork->vector.vz = 0;
        ApplyMatrixSV(&g_MagicCutWork->matrix, &g_MagicCutWork->vector, &g_MagicCutWork->vector);
        g_MagicCutEye.vx = g_MagicCutWork->vector.vx + g_MagicCutTarget.vx;
        g_MagicCutEye.vy = g_MagicCutWork->vector.vy + g_MagicCutTarget.vy;
        g_MagicCutEye.vz = g_MagicCutWork->vector.vz + g_MagicCutTarget.vz;
    } else if (step == 3) {
        if ((g_BattleHitTargetMask >> effect->startFrame) & 1) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateHalves)];
            child->startFrame = effect->startFrame++;
        } else {
            effect->startFrame++;
        }
    }
    g_BattleCameraPos = g_MagicCutEye;
    g_BattleCameraTarget = g_MagicCutTarget;
    if (++effect->frame >= g_MagicCutLength) {
        effect->startFrame = EFFECT_DONE;
    }
}

void MagicDrawGlint(void) {
    MagicOdinEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, effect->scale, 0);
    g_MagicGlint.frameIndex = effect->frame | 0x8000;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicGlint, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        if (++effect->frame >= (u8)g_MagicGlintFrames.frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Around the horse and its rider.
void MagicSpawnGlints(s32 count) {
    MagicOdinEffect* child;
    s32 i;

    for (i = 0; i < count; i++) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawGlint)];
        BattleGetPartPosition(3, g_MagicGlintBones[rand() % 6], &child->pos);
        child->pos.vx += rand() % 400 - 200;
        child->pos.vy += rand() % 400 - 200;
        child->pos.vz += rand() % 400 - 200;
        child->scale = rand() % 4096 + 0x1000;
    }
}

// The sword as it was some frames ago.
void MagicDrawGhost(void) {
    MagicOdinEffect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;

    if (frame + effect->startFrame < 15) {
        if (frame < 9) {
            g_MagicGhost.color = (frame << 12) / 9;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    } else {
        effect->startFrame = EFFECT_DONE;
        return;
    }
    CompMatrix(&g_MagicView, effect->matrix, g_MagicGhostView);
    SetRotMatrix(g_MagicGhostView);
    SetTransMatrix(g_MagicGhostView);
    SetFarColor(0, 0, 0);
    g_BattlePrim = BattleModelAddPrims(&g_MagicGhost, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicSpawnGhosts(void) {
    MagicOdinEffect* effect = CURRENT_EFFECT;
    MagicOdinEffect* child;

    if (!g_BattlePaused) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawGhost)];
        child->startFrame = effect->frame;
        BattleComputeRelativeMatrix(&g_MagicView, &g_BattleModels[3].boneTransforms[ODIN_SWORD_BONE].m,
                                    &g_MagicGhostMatrices[effect->frame]);
        child->matrix = &g_MagicGhostMatrices[effect->frame];
        if (++effect->frame >= 9) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// How far to move a point to have it that far from another one.
void MagicGetStretch(SVECTOR* from, SVECTOR* to, s32 length, SVECTOR* out) {
    VECTOR delta;

    delta.vx = to->vx - from->vx;
    delta.vy = to->vy - from->vy;
    delta.vz = to->vz - from->vz;
    VectorNormal(&delta, &delta);
    out->vx = from->vx + ((length * delta.vx) >> 12) - to->vx;
    out->vy = from->vy + ((length * delta.vy) >> 12) - to->vy;
    out->vz = from->vz + ((length * delta.vz) >> 12) - to->vz;
}
