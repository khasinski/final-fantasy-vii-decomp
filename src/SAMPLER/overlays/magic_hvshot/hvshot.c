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
    s16 StartFrame; // the particles keep their sprite index (0-2) here
    s16 AnimationFrame;
    s16 TargetIndex;
    s16 CasterIndex;
    SVECTOR Pos;
    SVECTOR Velocity;
    s16 Scale;
    char pad[6];
} HvshotData;

typedef struct {
    SVECTOR rot;
    SVECTOR spin; // added to rot every frame
} HvshotTumble;

extern HvshotData g_BattleEffectSlots[];

u_long hvshot_texture[] = {
#include "magic_hvshot/hvshot_texture.inc"
};
s32 hvshot_charge_model[] = {
#include "magic_hvshot/hvshot_charge_model.inc"
};
MATRIX hvshot_charge_matrix = {
    {
        {4096},
        {0, 4096},
        {0, 0, 4096},
    },
    {0, 0, -180},
};
ModelRenderDesc hvshot_charge_desc = {hvshot_charge_model, 0, 0, 128, 0, 0};
SVECTOR hvshot_charge_rot1 = {0, 0, 0, 0};
SVECTOR hvshot_charge_rot2 = {0, 0, 0, 0};
s32* hvshot_unused_model = &hvshot_charge_model[1];
VECTOR hvshot_charge_scale2 = {4608, 4608, 4608, 0};
BattleSpriteDesc hvshot_spark_desc[3] = {
    {-16, -16, 128, 0, 32, 32, 128, 128, 128, 46, 44, MAGIC_CLUT(0)},
    {-12, -12, 128, 32, 24, 24, 128, 128, 128, 46, 44, MAGIC_CLUT(0)},
    {-8, -8, 128, 56, 16, 16, 128, 128, 128, 46, 44, MAGIC_CLUT(0)},
};
BattleSpriteDesc hvshot_debris_desc[3] = {
    {-16, -16, 160, 0, 32, 32, 128, 128, 128, 44, 44, MAGIC_CLUT(1)},
    {-12, -12, 152, 32, 24, 24, 128, 128, 128, 44, 44, MAGIC_CLUT(1)},
    {-8, -8, 144, 56, 16, 16, 128, 128, 128, 44, 44, MAGIC_CLUT(1)},
};
BattleSpriteDesc hvshot_hit_spark_desc[3] = {
    {-16, -16, 128, 0, 32, 32, 128, 128, 128, 46, 44, MAGIC_CLUT(0)},
    {-12, -12, 128, 32, 24, 24, 128, 128, 128, 46, 44, MAGIC_CLUT(0)},
    {-8, -8, 128, 56, 16, 16, 128, 128, 128, 46, 44, MAGIC_CLUT(0)},
};
MATRIX hvshot_unused_matrix;
HvshotTumble hvshot_debris_tumble[100]; // one per effect slot

// Two copies of the charge model on the gun, growing and turning against each
// other. The screen turns white at the end.
static void HvshotRenderCharge(void) {
    VECTOR scale;
    MATRIX matrix;
    s32 unused[6];
    HvshotData* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame = effect->AnimationFrame;

    if (frame < CHARGE_LENGTH) {
        scale.vx = scale.vy = scale.vz = frame * 0xE00 / CHARGE_LENGTH + 0x200;
        if (g_BattlePaused == 0) {
            hvshot_charge_rot1.vz += 0x280;
            hvshot_charge_rot2.vz -= 0x1C0;
        }
        RotMatrixYXZ(&hvshot_charge_rot1, &hvshot_charge_matrix);
        ScaleMatrix(&hvshot_charge_matrix, &scale);
        CompMatrix(&g_BattleWeaponModels[effect->CasterIndex].bones[0].m, &hvshot_charge_matrix, &matrix);
        SetRotMatrix(&matrix);
        SetTransMatrix(&matrix);
        hvshot_charge_desc.flags = 0;
        g_BattlePrim = BattleModelAddPrims2(&hvshot_charge_desc, g_cDb->ot, 12, g_BattlePrim);
        RotMatrixYXZ(&hvshot_charge_rot2, &hvshot_charge_matrix);
        ScaleMatrix(&hvshot_charge_matrix, &scale);
        CompMatrix(&g_BattleWeaponModels[effect->CasterIndex].bones[0].m, &hvshot_charge_matrix, &matrix);
        ScaleMatrix(&matrix, &hvshot_charge_scale2);
        SetRotMatrix(&matrix);
        hvshot_charge_desc.flags = MODEL_SEMI_TRANS;
        g_BattlePrim = BattleModelAddPrims2(&hvshot_charge_desc, g_cDb->ot, 12, g_BattlePrim);
        if (frame == CHARGE_LENGTH - 1) {
            BattleFixedPointRampInit(1);
            effect->StartFrame = EFFECT_DONE;
        }
    } else {
        effect->StartFrame = EFFECT_DONE;
    }
    if (g_BattlePaused == 0) {
        effect->AnimationFrame++;
    }
}

// A spark drawn into the charge.
static void HvshotRenderSpark(void) {
    HvshotData* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame;

    frame = effect->AnimationFrame;
    if (frame < SPARK_FADE_FRAMES) {
        frame *= 32;
        hvshot_spark_desc[effect->StartFrame].r = hvshot_spark_desc[effect->StartFrame].g =
            hvshot_spark_desc[effect->StartFrame].b = frame;
    } else {
        frame -= SPARK_FADE_FRAMES;
        if (frame < SPARK_FLIGHT_FRAMES - SPARK_FADE_FRAMES) {
            hvshot_spark_desc[effect->StartFrame].r = hvshot_spark_desc[effect->StartFrame].g =
                hvshot_spark_desc[effect->StartFrame].b = 128;
        } else {
            effect->StartFrame = EFFECT_DONE;
            return;
        }
    }
    BattleSetBillboardMatrix(&effect->Pos, effect->Scale, 0);
    g_BattlePrim = BattleEffectSpriteAdd(&hvshot_spark_desc[effect->StartFrame], g_cDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        effect->AnimationFrame++;
        effect->Pos.vx += effect->Velocity.vx;
        effect->Pos.vy += effect->Velocity.vy;
        effect->Pos.vz += effect->Velocity.vz;
    }
}

// Tumbles and falls until it fades out or reaches the ground.
static void HvshotRenderDebris(void) {
    MATRIX matrix;
    VECTOR scale;
    s32 flag;
    HvshotData* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame;

    if (effect->AnimationFrame < PARTICLE_HOLD_FRAMES) {
        hvshot_debris_desc[effect->StartFrame].r = hvshot_debris_desc[effect->StartFrame].g =
            hvshot_debris_desc[effect->StartFrame].b = 128;
        hvshot_debris_desc[effect->StartFrame].code = 0x2C; // POLY_FT4
    } else {
        frame = effect->AnimationFrame - PARTICLE_HOLD_FRAMES;
        if (frame >= PARTICLE_FADE_FRAMES) {
            effect->StartFrame = EFFECT_DONE;
            return;
        }
        hvshot_debris_desc[effect->StartFrame].r = hvshot_debris_desc[effect->StartFrame].g =
            hvshot_debris_desc[effect->StartFrame].b = -(frame * 128) / PARTICLE_FADE_FRAMES + 128;
        hvshot_debris_desc[effect->StartFrame].code = 0x2E; // semi-transparent
    }
    RotMatrixYXZ(&hvshot_debris_tumble[g_BattleEffectCursor].rot, &matrix);
    scale.vx = scale.vy = scale.vz = effect->Scale;
    ScaleMatrix(&matrix, &scale);
    SetRotMatrix(&g_BattleWorldView.m);
    SetTransMatrix(&g_BattleWorldView.m);
    RotTrans(&effect->Pos, (VECTOR*)matrix.t, &flag);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    g_BattlePrim = BattleEffectSpriteAdd(&hvshot_debris_desc[effect->StartFrame], g_cDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        effect->AnimationFrame++;
        effect->Pos.vx += effect->Velocity.vx;
        effect->Pos.vy += effect->Velocity.vy;
        effect->Pos.vz += effect->Velocity.vz;
        effect->Velocity.vy += 10;
        hvshot_debris_tumble[g_BattleEffectCursor].rot.vx += hvshot_debris_tumble[g_BattleEffectCursor].spin.vx;
        hvshot_debris_tumble[g_BattleEffectCursor].rot.vy += hvshot_debris_tumble[g_BattleEffectCursor].spin.vy;
        hvshot_debris_tumble[g_BattleEffectCursor].rot.vz += hvshot_debris_tumble[g_BattleEffectCursor].spin.vz;
        if (effect->Pos.vy > 0) {
            effect->StartFrame = EFFECT_DONE;
        }
    }
}

// A spark that flies off the target in a straight line.
static void HvshotRenderHitSpark(void) {
    HvshotData* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    s32 frame;

    frame = effect->AnimationFrame;
    if (frame < PARTICLE_HOLD_FRAMES) {
        hvshot_hit_spark_desc[effect->StartFrame].r = hvshot_hit_spark_desc[effect->StartFrame].g =
            hvshot_hit_spark_desc[effect->StartFrame].b = 128;
    } else {
        frame -= PARTICLE_HOLD_FRAMES;
        if (frame >= PARTICLE_FADE_FRAMES) {
            effect->StartFrame = EFFECT_DONE;
            return;
        }
        // - 128 is + 128 in a byte
        hvshot_hit_spark_desc[effect->StartFrame].r = hvshot_hit_spark_desc[effect->StartFrame].g =
            hvshot_hit_spark_desc[effect->StartFrame].b = -(frame * 128) / PARTICLE_FADE_FRAMES - 128;
    }
    BattleSetBillboardMatrix(&effect->Pos, effect->Scale, 0);
    g_BattlePrim = BattleEffectSpriteAdd(&hvshot_hit_spark_desc[effect->StartFrame], g_cDb->ot, 12, g_BattlePrim);
    if (g_BattlePaused == 0) {
        effect->AnimationFrame++;
        effect->Pos.vx += effect->Velocity.vx;
        effect->Pos.vy += effect->Velocity.vy;
        effect->Pos.vz += effect->Velocity.vz;
        if (effect->Pos.vy > 0) {
            effect->StartFrame = EFFECT_DONE;
        }
    }
}

static void HvshotAnimationUpdate(void) {
    SVECTOR rot;
    SVECTOR offset;
    MATRIX matrix;
    MATRIX gun;
    VECTOR start;
    s32 flag;
    HvshotData* effect = &g_BattleEffectSlots[g_BattleEffectCursor];
    HvshotData* child;
    s32 frame;
    s32 i;
    s32 slot;
    s32 rnd;

    if (g_BattlePaused == 0) {
        frame = effect->AnimationFrame;
        if (frame >= CHARGE_FRAME) {
            frame -= CHARGE_FRAME;
            if (frame < CHARGE_LENGTH) {
                if (frame == 0) {
                    child = &g_BattleEffectSlots[BattleEffectRegister(HvshotRenderCharge)];
                    child->TargetIndex = effect->TargetIndex;
                    child->CasterIndex = effect->CasterIndex;
                    BattlePlaySoundCentered(SFX_028);
                }
                if (frame < CHARGE_LENGTH - SPARK_FLIGHT_FRAMES) {
                    BattleComputeRelativeMatrix(&g_BattleWorldView.m,
                                                &g_BattleWeaponModels[effect->CasterIndex].bones[0].m, &gun);
                    for (i = 0; i < 2; i++) {
                        child = &g_BattleEffectSlots[BattleEffectRegister(HvshotRenderSpark)];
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
                        child->Pos.vx = start.vx;
                        child->Pos.vy = start.vy;
                        child->Pos.vz = start.vz;
                        child->Velocity.vx = (matrix.t[0] - start.vx) / SPARK_FLIGHT_FRAMES;
                        child->Velocity.vy = (matrix.t[1] - start.vy) / SPARK_FLIGHT_FRAMES;
                        child->Velocity.vz = (matrix.t[2] - start.vz) / SPARK_FLIGHT_FRAMES;
                        rnd = rand();
                        child->Scale = 0x1000;
                        child->StartFrame = rnd % LEN(hvshot_spark_desc);
                    }
                }
            } else {
                frame -= CHARGE_LENGTH;
                if (frame < HIT_LENGTH) {
                    if (frame == 0) {
                        BattleFixedPointRampReconfigure(2);
                        *BattleEventQueuePush(BATTLE_EVENT_TARGET_IMPACT) = effect->TargetIndex;
                        for (i = 0; i < DEBRIS_COUNT; i++) {
                            slot = BattleEffectRegister(HvshotRenderDebris);
                            child = &g_BattleEffectSlots[slot];
                            BattleGetPartPosition(effect->TargetIndex,
                                                  g_BattleModels[effect->TargetIndex].boneIndices[0], &child->Pos);
                            offset.vx = offset.vy = 0;
                            offset.vz = -100 - rand() % 200;
                            rot.vx = (rand() & 0x7FF) - 0x400;
                            rot.vy = g_BattleModels[effect->CasterIndex].rootRot.vy + (rand() & 0x7FF) + 0x400;
                            rot.vz = 0;
                            RotMatrixYXZ(&rot, &matrix);
                            ApplyMatrixSV(&matrix, &offset, &child->Velocity);
                            child->Scale = rand() % 0x1800 + 0x800;
                            child->StartFrame = rand() % LEN(hvshot_debris_desc);
                            hvshot_debris_tumble[slot].rot.vx = rand() & 0xFFF;
                            hvshot_debris_tumble[slot].rot.vy = rand() & 0xFFF;
                            hvshot_debris_tumble[slot].rot.vz = rand() & 0xFFF;
                            hvshot_debris_tumble[slot].spin.vx = rand() % 150 + 50;
                            hvshot_debris_tumble[slot].spin.vy = rand() % 150 + 50;
                            hvshot_debris_tumble[slot].spin.vz = rand() % 150 + 50;
                        }
                        for (i = 0; i < HIT_SPARK_COUNT; i++) {
                            child = &g_BattleEffectSlots[BattleEffectRegister(HvshotRenderHitSpark)];
                            BattleGetPartPosition(effect->TargetIndex,
                                                  g_BattleModels[effect->TargetIndex].boneIndices[0], &child->Pos);
                            offset.vx = offset.vy = 0;
                            offset.vz = -500 - rand() % 300;
                            rot.vx = (rand() & 0x7FF) - 0x400;
                            rot.vy = g_BattleModels[effect->CasterIndex].rootRot.vy + (rand() & 0x7FF) + 0x400;
                            rot.vz = 0;
                            RotMatrixYXZ(&rot, &matrix);
                            ApplyMatrixSV(&matrix, &offset, &child->Velocity);
                            child->Scale = rand() % 0x1800 + 0x800;
                            child->StartFrame = rand() % LEN(hvshot_hit_spark_desc);
                        }
                    }
                } else {
                    frame -= HIT_LENGTH;
                    if (frame >= END_DELAY) {
                        effect->StartFrame = EFFECT_DONE;
                    }
                }
            }
        }
        effect->AnimationFrame++;
    }
}

static void HvshotAttachToTarget(s32 target, s32 caster) {
    HvshotData* effect;

    effect = &g_BattleEffectSlots[BattleEffectRegister(HvshotAnimationUpdate)];
    effect->TargetIndex = target;
    effect->CasterIndex = caster;
}

void MAGIC_Hvshot(s32 targetMask, s32 caster) {
    BattleSetLoadTimToVram(hvshot_texture, 0, 0, 0);
    MagicAnimationRegister(targetMask, caster, 0, HvshotAttachToTarget);
}
