//! PSYQ=3.3 CC1=2.6.3

#include "common.h"
#include "magic/magic.h"
#include "magic/magic_private.h"
#include "battle/battle.h"

// Heavy Shot (Hvshot): energy gathers at the caster's gun, then hits the
// target and throws up debris and sparks.

#define CHARGE_FRAME 15
#define CHARGE_LENGTH 22
#define HIT_LENGTH 7
#define END_DELAY 15

#define SPARK_FADE_FRAMES 4
#define SPARK_FLIGHT_FRAMES 8

#define PARTICLE_HOLD_FRAMES 14
#define PARTICLE_FADE_FRAMES 8
#define DEBRIS_COUNT 50
#define HIT_SPARK_COUNT 30

typedef struct {
    s16 startFrame; // the particles keep their sprite index (0-2) here
    s16 frame;
    s16 target;
    s16 caster;
    SVECTOR pos;
    SVECTOR velocity;
    s16 scale;
    char pad[6];
} MagicHeavyShotEffect;

typedef struct {
    SVECTOR rot;
    SVECTOR spin; // added to rot every frame
} MagicTumble;

extern MagicHeavyShotEffect g_BattleEffectSlots[];

u_long g_MagicTexture[] = {
#include "magic_hvshot/g_MagicTexture.inc"
};
s32 g_HvshotChargeModel[] = {
#include "magic_hvshot/g_HvshotChargeModel.inc"
};
MATRIX g_MagicChargeMatrix = {
    {
        {4096},
        {0, 4096},
        {0, 0, 4096},
    },
    {0, 0, -180},
};
ModelRenderDesc g_MagicCharge = {g_HvshotChargeModel, 0, 0, 128, 0, 0};
SVECTOR g_MagicChargeRotation1 = {0, 0, 0, 0};
SVECTOR g_MagicChargeRotation2 = {0, 0, 0, 0};
s32* g_HvshotUnusedModel = &g_HvshotChargeModel[1];
VECTOR g_MagicChargeScale = {4608, 4608, 4608, 0};
BattleSpriteDesc g_MagicSparks[3] = {
    {-16, -16, 128, 0, 32, 32, 128, 128, 128, 46, 44, MAGIC_CLUT(0)},
    {-12, -12, 128, 32, 24, 24, 128, 128, 128, 46, 44, MAGIC_CLUT(0)},
    {-8, -8, 128, 56, 16, 16, 128, 128, 128, 46, 44, MAGIC_CLUT(0)},
};
BattleSpriteDesc g_MagicDebris[3] = {
    {-16, -16, 160, 0, 32, 32, 128, 128, 128, 44, 44, MAGIC_CLUT(1)},
    {-12, -12, 152, 32, 24, 24, 128, 128, 128, 44, 44, MAGIC_CLUT(1)},
    {-8, -8, 144, 56, 16, 16, 128, 128, 128, 44, 44, MAGIC_CLUT(1)},
};
BattleSpriteDesc g_MagicHitSparks[3] = {
    {-16, -16, 128, 0, 32, 32, 128, 128, 128, 46, 44, MAGIC_CLUT(0)},
    {-12, -12, 128, 32, 24, 24, 128, 128, 128, 46, 44, MAGIC_CLUT(0)},
    {-8, -8, 128, 56, 16, 16, 128, 128, 128, 46, 44, MAGIC_CLUT(0)},
};
MATRIX g_MagicUnusedMatrix;
MagicTumble g_MagicDebrisTumble[100]; // one per effect slot

// Two copies of the charge model on the gun, growing and turning against each
// other. The screen turns white at the end.
static void MagicDrawCharge(void) {
    VECTOR scale;
    MATRIX matrix;
    s32 unused[6];
    MagicHeavyShotEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = effect->frame;

    if (frame < CHARGE_LENGTH) {
        scale.vx = scale.vy = scale.vz = frame * 0xE00 / CHARGE_LENGTH + 0x200;
        if (g_BattlePaused == 0) {
            g_MagicChargeRotation1.vz += 0x280;
            g_MagicChargeRotation2.vz -= 0x1C0;
        }
        RotMatrixYXZ(&g_MagicChargeRotation1, &g_MagicChargeMatrix);
        ScaleMatrix(&g_MagicChargeMatrix, &scale);
        CompMatrix(&g_BattleWeaponModels[effect->caster].bones[0].m, &g_MagicChargeMatrix, &matrix);
        SetRotMatrix(&matrix);
        SetTransMatrix(&matrix);
        g_MagicCharge.flags = 0;
        g_BattlePrim = BattleModelAddPrims(&g_MagicCharge, g_CurrentDb->ot, 12, g_BattlePrim);
        RotMatrixYXZ(&g_MagicChargeRotation2, &g_MagicChargeMatrix);
        ScaleMatrix(&g_MagicChargeMatrix, &scale);
        CompMatrix(&g_BattleWeaponModels[effect->caster].bones[0].m, &g_MagicChargeMatrix, &matrix);
        ScaleMatrix(&matrix, &g_MagicChargeScale);
        SetRotMatrix(&matrix);
        g_MagicCharge.flags = MODEL_SEMI_TRANS;
        g_BattlePrim = BattleModelAddPrims(&g_MagicCharge, g_CurrentDb->ot, 12, g_BattlePrim);
        if (frame == CHARGE_LENGTH - 1) {
            BattleScreenFlashIn(1);
            effect->startFrame = EFFECT_DONE;
        }
    } else {
        effect->startFrame = EFFECT_DONE;
    }
    if (g_BattlePaused == 0) {
        effect->frame++;
    }
}

// A spark drawn into the charge.
static void MagicDrawSpark(void) {
    MagicHeavyShotEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame;

    frame = effect->frame;
    if (frame < SPARK_FADE_FRAMES) {
        frame *= 32;
        g_MagicSparks[effect->startFrame].r = g_MagicSparks[effect->startFrame].g =
            g_MagicSparks[effect->startFrame].b = frame;
    } else {
        frame -= SPARK_FADE_FRAMES;
        if (frame < SPARK_FLIGHT_FRAMES - SPARK_FADE_FRAMES) {
            g_MagicSparks[effect->startFrame].r = g_MagicSparks[effect->startFrame].g =
                g_MagicSparks[effect->startFrame].b = 128;
        } else {
            effect->startFrame = EFFECT_DONE;
            return;
        }
    }
    BattleSetBillboardMatrix(&effect->pos, effect->scale, 0);
    g_BattlePrim = BattleEffectSpriteAdd(&g_MagicSparks[effect->startFrame], g_CurrentDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        effect->frame++;
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
    }
}

// Tumbles and falls until it fades out or reaches the ground.
static void MagicDrawDebris(void) {
    MATRIX matrix;
    VECTOR scale;
    s32 flag;
    MagicHeavyShotEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame;

    if (effect->frame < PARTICLE_HOLD_FRAMES) {
        g_MagicDebris[effect->startFrame].r = g_MagicDebris[effect->startFrame].g =
            g_MagicDebris[effect->startFrame].b = 128;
        g_MagicDebris[effect->startFrame].code = 0x2C; // POLY_FT4
    } else {
        frame = effect->frame - PARTICLE_HOLD_FRAMES;
        if (frame >= PARTICLE_FADE_FRAMES) {
            effect->startFrame = EFFECT_DONE;
            return;
        }
        g_MagicDebris[effect->startFrame].r = g_MagicDebris[effect->startFrame].g =
            g_MagicDebris[effect->startFrame].b = -(frame * 128) / PARTICLE_FADE_FRAMES + 128;
        g_MagicDebris[effect->startFrame].code = 0x2E; // semi-transparent
    }
    RotMatrixYXZ(&g_MagicDebrisTumble[g_BattleEffectCursor].rot, &matrix);
    scale.vx = scale.vy = scale.vz = effect->scale;
    ScaleMatrix(&matrix, &scale);
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    RotTrans(&effect->pos, (VECTOR*)matrix.t, &flag);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    g_BattlePrim = BattleEffectSpriteAdd(&g_MagicDebris[effect->startFrame], g_CurrentDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        effect->frame++;
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->velocity.vy += 10;
        g_MagicDebrisTumble[g_BattleEffectCursor].rot.vx += g_MagicDebrisTumble[g_BattleEffectCursor].spin.vx;
        g_MagicDebrisTumble[g_BattleEffectCursor].rot.vy += g_MagicDebrisTumble[g_BattleEffectCursor].spin.vy;
        g_MagicDebrisTumble[g_BattleEffectCursor].rot.vz += g_MagicDebrisTumble[g_BattleEffectCursor].spin.vz;
        if (effect->pos.vy > 0) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// A spark that flies off the target in a straight line.
static void MagicDrawHitSpark(void) {
    MagicHeavyShotEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame;

    frame = effect->frame;
    if (frame < PARTICLE_HOLD_FRAMES) {
        g_MagicHitSparks[effect->startFrame].r = g_MagicHitSparks[effect->startFrame].g =
            g_MagicHitSparks[effect->startFrame].b = 128;
    } else {
        frame -= PARTICLE_HOLD_FRAMES;
        if (frame >= PARTICLE_FADE_FRAMES) {
            effect->startFrame = EFFECT_DONE;
            return;
        }
        // - 128 is + 128 in a byte
        g_MagicHitSparks[effect->startFrame].r = g_MagicHitSparks[effect->startFrame].g =
            g_MagicHitSparks[effect->startFrame].b = -(frame * 128) / PARTICLE_FADE_FRAMES - 128;
    }
    BattleSetBillboardMatrix(&effect->pos, effect->scale, 0);
    g_BattlePrim = BattleEffectSpriteAdd(&g_MagicHitSparks[effect->startFrame], g_CurrentDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        effect->frame++;
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        if (effect->pos.vy > 0) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

static void MagicUpdatePair(void) {
    SVECTOR rot;
    SVECTOR offset;
    MATRIX matrix;
    MATRIX gun;
    VECTOR start;
    s32 flag;
    MagicHeavyShotEffect* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    MagicHeavyShotEffect* child;
    s32 frame;
    s32 i;
    s32 slot;
    s32 rnd;

    if (g_BattlePaused == 0) {
        frame = effect->frame;
        if (frame >= CHARGE_FRAME) {
            frame -= CHARGE_FRAME;
            if (frame < CHARGE_LENGTH) {
                if (frame == 0) {
                    child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawCharge)];
                    child->target = effect->target;
                    child->caster = effect->caster;
                    BattlePlaySoundCentered(SFX_028);
                }
                if (frame < CHARGE_LENGTH - SPARK_FLIGHT_FRAMES) {
                    BattleComputeRelativeMatrix(&g_BattleWorldView.m,
                                                &g_BattleWeaponModels[effect->caster].bones[0].m, &gun);
                    for (i = 0; i < 2; i++) {
                        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpark)];
                        offset.vx = offset.vy = 0;
                        offset.vz = -(rand() % 1000 + 1000);
                        rot.vx = (rand() & 0x3FF) - 0x200;
                        rot.vy = (rand() & 0x3FF) - 0x200;
                        rot.vz = 0;
                        RotMatrixYXZ(&rot, &matrix);
                        // Bug: the charge is at (0, 0, -180), so the sparks meet beside it.
                        matrix.t[0] = matrix.t[1] = matrix.t[2] = -180;
                        CompMatrix(&gun, &matrix, &matrix);
                        SetRotMatrix(&matrix);
                        SetTransMatrix(&matrix);
                        RotTrans(&offset, &start, &flag);
                        child->pos.vx = start.vx;
                        child->pos.vy = start.vy;
                        child->pos.vz = start.vz;
                        child->velocity.vx = (matrix.t[0] - start.vx) / SPARK_FLIGHT_FRAMES;
                        child->velocity.vy = (matrix.t[1] - start.vy) / SPARK_FLIGHT_FRAMES;
                        child->velocity.vz = (matrix.t[2] - start.vz) / SPARK_FLIGHT_FRAMES;
                        rnd = rand();
                        child->scale = 0x1000;
                        child->startFrame = rnd % LEN(g_MagicSparks);
                    }
                }
            } else {
                frame -= CHARGE_LENGTH;
                if (frame < HIT_LENGTH) {
                    if (frame == 0) {
                        BattleScreenFlashOut(2);
                        *BattleEventQueuePush(BATTLE_EVENT_TARGET_IMPACT) = effect->target;
                        for (i = 0; i < DEBRIS_COUNT; i++) {
                            slot = BattleEffectRegister(MagicDrawDebris);
                            child = &g_BattleEffectSlots[slot];
                            BattleGetPartPosition(effect->target,
                                                  g_BattleModels[effect->target].boneIndices[0], &child->pos);
                            offset.vx = offset.vy = 0;
                            offset.vz = -100 - rand() % 200;
                            rot.vx = (rand() & 0x7FF) - 0x400;
                            rot.vy = g_BattleModels[effect->caster].rootRot.vy + (rand() & 0x7FF) + 0x400;
                            rot.vz = 0;
                            RotMatrixYXZ(&rot, &matrix);
                            ApplyMatrixSV(&matrix, &offset, &child->velocity);
                            child->scale = rand() % 0x1800 + 0x800;
                            child->startFrame = rand() % LEN(g_MagicDebris);
                            g_MagicDebrisTumble[slot].rot.vx = rand() & 0xFFF;
                            g_MagicDebrisTumble[slot].rot.vy = rand() & 0xFFF;
                            g_MagicDebrisTumble[slot].rot.vz = rand() & 0xFFF;
                            g_MagicDebrisTumble[slot].spin.vx = rand() % 150 + 50;
                            g_MagicDebrisTumble[slot].spin.vy = rand() % 150 + 50;
                            g_MagicDebrisTumble[slot].spin.vz = rand() % 150 + 50;
                        }
                        for (i = 0; i < HIT_SPARK_COUNT; i++) {
                            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawHitSpark)];
                            BattleGetPartPosition(effect->target,
                                                  g_BattleModels[effect->target].boneIndices[0], &child->pos);
                            offset.vx = offset.vy = 0;
                            offset.vz = -500 - rand() % 300;
                            rot.vx = (rand() & 0x7FF) - 0x400;
                            rot.vy = g_BattleModels[effect->caster].rootRot.vy + (rand() & 0x7FF) + 0x400;
                            rot.vz = 0;
                            RotMatrixYXZ(&rot, &matrix);
                            ApplyMatrixSV(&matrix, &offset, &child->velocity);
                            child->scale = rand() % 0x1800 + 0x800;
                            child->startFrame = rand() % LEN(g_MagicHitSparks);
                        }
                    }
                } else {
                    frame -= HIT_LENGTH;
                    if (frame >= END_DELAY) {
                        effect->startFrame = EFFECT_DONE;
                    }
                }
            }
        }
        effect->frame++;
    }
}

static void MagicAttachTarget(s32 target, s32 caster) {
    MagicHeavyShotEffect* effect;

    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdatePair)];
    effect->target = target;
    effect->caster = caster;
}

void MAGIC_Hvshot(s32 targetMask, s32 caster) {
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    MagicAnimationRegister(targetMask, caster, 0, MagicAttachTarget);
}
