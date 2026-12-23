//! PSYQ=3.3 CC1=2.6.3
#include "weapon_model.h"

#define CHARGE_FRAMES 22
#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame; // of a spark: its picture
    s16 frame;
    s16 target;
    s16 caster;
    SVECTOR pos;
    s16 velocityX;
    s16 velocityY;
    s16 velocityZ;
    s16 pad16;
    s16 scale;
    s16 pad1A[3];
} MagicBreakEffect;

extern MagicBreakEffect g_BattleEffectSlots[];
extern MATRIX g_MagicBallMatrix;
extern ModelRenderDesc g_MagicBall;
extern SVECTOR g_MagicBallRotation;
extern SVECTOR g_MagicHaloRotation;
extern VECTOR g_MagicHaloScale;
extern SpriteRenderDesc g_MagicSpark;
extern SpriteRenderDesc g_MagicBurst;

void BattleComputeRelativeMatrix(MATRIX* camera, MATRIX* local, MATRIX* out);
void MagicUpdatePair(void);

// The ball that grows at the tip of the weapon, and its halo.
void MagicDrawBall(void) {
    MagicBreakEffect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;
    VECTOR scale;
    MATRIX view;
    SVECTOR unused[3];

    if (frame < CHARGE_FRAMES) {
        scale.vx = scale.vy = scale.vz = frame * 448 / CHARGE_FRAMES + 64;
        if (!g_BattlePaused) {
            g_MagicBallRotation.vz += 0x280;
            g_MagicHaloRotation.vz -= 0x1C0;
        }
        RotMatrixYXZ(&g_MagicBallRotation, &g_MagicBallMatrix);
        ScaleMatrix(&g_MagicBallMatrix, &scale);
        CompMatrix(&g_BattleWeaponModels[effect->caster].bones[0].m, &g_MagicBallMatrix, &view);
        SetRotMatrix(&view);
        SetTransMatrix(&view);
        g_MagicBall.flags = 0;
        g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBall, g_cDb->ot, 12, g_MagicPrimBuffer);
        RotMatrixYXZ(&g_MagicHaloRotation, &g_MagicBallMatrix);
        ScaleMatrix(&g_MagicBallMatrix, &scale);
        CompMatrix(&g_BattleWeaponModels[effect->caster].bones[0].m, &g_MagicBallMatrix, &view);
        ScaleMatrix(&view, &g_MagicHaloScale);
        SetRotMatrix(&view);
        g_MagicBall.flags = 8;
        g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicBall, g_cDb->ot - 4, 12, g_MagicPrimBuffer);
        if (frame == CHARGE_FRAMES - 1) {
            BattleFixedPointRampInit(1);
            effect->startFrame = EFFECT_DONE;
        }
    } else {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

// Sparks fly into the ball.
void MagicDrawSpark(void) {
    MagicBreakEffect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;

    if (frame < 4) {
        g_MagicSpark.color.r = g_MagicSpark.color.g = g_MagicSpark.color.b = frame << 5;
    } else {
        frame -= 4;
        if (frame < 4) {
            g_MagicSpark.color.r = g_MagicSpark.color.g = g_MagicSpark.color.b = 0x80;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }
    BattleSetBillboardMatrix(&effect->pos, effect->scale, 0);
    g_MagicSpark.frameIndex = effect->startFrame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSpark, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        effect->pos.vx += effect->velocityX;
        effect->pos.vy += effect->velocityY;
        effect->pos.vz += effect->velocityZ;
    }
}

// The same sprites burst from the target.
void MagicDrawBurst(void) {
    MagicBreakEffect* effect = CURRENT_EFFECT;
    s32 frame = effect->frame;

    if (frame < 5) {
        g_MagicBurst.color.r = g_MagicBurst.color.g = g_MagicBurst.color.b = 0x80;
    } else {
        frame -= 5;
        if (frame < 10) {
            g_MagicBurst.color.r = g_MagicBurst.color.g = g_MagicBurst.color.b = -(frame << 7) / 10 + 0x80;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }
    BattleSetBillboardMatrix(&effect->pos, effect->scale, 0);
    g_MagicBurst.frameIndex = effect->startFrame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicBurst, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        effect->pos.vx += effect->velocityX;
        effect->pos.vy += effect->velocityY;
        effect->pos.vz += effect->velocityZ;
        effect->velocityX = effect->velocityX * 15 >> 4;
        effect->velocityY = effect->velocityY * 15 >> 4;
        effect->velocityZ = effect->velocityZ * 15 >> 4;
        if (effect->pos.vy > 0) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicUpdatePair(void) {
    MagicBreakEffect* effect = CURRENT_EFFECT;
    MagicBreakEffect* child;
    SVECTOR rotation;
    SVECTOR offset;
    MATRIX matrix;
    MATRIX weapon;
    VECTOR start;
    s32 flag;
    s32 frame;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    frame = effect->frame;
    if (frame >= 0) {
        if (frame < CHARGE_FRAMES) {
            if (frame == 0) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBall)];
                child->target = effect->target;
                child->caster = effect->caster;
                BattleAkaoCommand(0x20, BattlePositionToStereoPan(&g_BattleModels[effect->caster].rootTrans), 0x28);
            }
            if (frame < 14) {
                BattleComputeRelativeMatrix(&g_BattleWorldView.m, &g_BattleWeaponModels[effect->caster].bones[0].m, &weapon);
                for (i = 0; i < 2; i++) {
                    child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpark)];
                    offset.vx = offset.vy = 0;
                    offset.vz = -(rand() % 1000 + 1000);
                    rotation.vx = (rand() & 0x3FF) - 0x200;
                    rotation.vy = (rand() & 0x3FF) - 0x200;
                    rotation.vz = 0;
                    RotMatrixYXZ(&rotation, &matrix);
                    matrix.t[0] = matrix.t[1] = matrix.t[2] = -180;
                    CompMatrix(&weapon, &matrix, &matrix);
                    SetRotMatrix(&matrix);
                    SetTransMatrix(&matrix);
                    RotTrans(&offset, &start, &flag);
                    child->pos.vx = start.vx;
                    child->pos.vy = start.vy;
                    child->pos.vz = start.vz;
                    child->velocityX = (matrix.t[0] - start.vx) / 8;
                    child->velocityY = (matrix.t[1] - start.vy) / 8;
                    child->velocityZ = (matrix.t[2] - start.vz) / 8;
                    child->startFrame = rand() % 3;
                    child->scale = 0x1000;
                }
            }
        } else {
            frame -= CHARGE_FRAMES;
            if (frame < 7) {
                if (frame == 0) {
                    BattleFixedPointRampReconfigure(2);
                    BattleQueueTargetImpact(effect->target);
                }
                if (frame < 3) {
                    for (i = 0; i < 20; i++) {
                        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBurst)];
                        BattleGetPartPosition(effect->target, g_BattleModels[effect->target].boneIndices[0], &child->pos);
                        offset.vx = offset.vy = 0;
                        offset.vz = -300 - rand() % 500;
                        rotation.vx = (rand() & 0x3FF) - 0x200;
                        rotation.vy = g_BattleModels[effect->caster].rootRot.vy + (rand() & 0x3FF) - 0x200;
                        rotation.vz = 0;
                        RotMatrixYXZ(&rotation, &matrix);
                        ApplyMatrixSV(&matrix, &offset, (SVECTOR*)&child->velocityX);
                        child->scale = rand() % 2048 + 0x800;
                        child->startFrame = rand() % 3;
                    }
                }
            } else {
                frame -= 7;
                if (frame >= 15) {
                    effect->startFrame = EFFECT_DONE;
                }
            }
        }
    }
    effect->frame++;
}
