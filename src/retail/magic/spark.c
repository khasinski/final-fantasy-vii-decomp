//! PSYQ=3.3 CC1=2.6.3
#include "spark.h"

extern VECTOR g_MagicBeamFront;
extern VECTOR g_MagicBeamFace;
extern SpriteRenderDesc g_MagicBeamStart;
extern SpriteRenderDesc g_MagicBeamEnd;
extern SpriteRenderDesc g_MagicSmokeSprite;
extern SpriteRenderDesc g_MagicMistSprite;
extern SVECTOR g_MagicSavedTrans[NUM_BATTLE_ACTOR];
extern MagicShake g_MagicShakes[NUM_BATTLE_ACTOR];
extern MagicSparkEffect* g_MagicPageTask;
extern u_long g_MagicTexture[];

void BattleSetMatrixPosition(SVECTOR* pos, s32 depthBias, MATRIX* matrix);

// A flat beam from the source to the effect. It turns about its own axis to face the camera.
void MagicDrawBeam(void) {
    MagicSparkEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    SVECTOR nearest;
    MATRIX matrix;
    MATRIX yaw;
    VECTOR scale;
    VECTOR heading;
    VECTOR direction;
    VECTOR view;
    VECTOR axis;
    s32 distance;
    s32 value;

    heading.vx = effect->pos.vx - g_MagicCasterPos.vx;
    heading.vy = 0;
    heading.vz = effect->pos.vz - g_MagicCasterPos.vz;
    distance = VectorNormal(&heading, &heading);
    MagicRotateAboutAxis(MagicGetRotationAxis(&g_MagicBeamFront, &heading, &direction), &yaw, &direction);
    direction.vx = effect->pos.vx - g_MagicCasterPos.vx;
    direction.vy = effect->pos.vy - g_MagicCasterPos.vy;
    direction.vz = effect->pos.vz - g_MagicCasterPos.vz;
    VectorNormal(&direction, &direction);
    MagicRotateAboutAxis(MagicGetRotationAxis(&heading, &direction, &view), &matrix, &view);
    MulMatrix2(&matrix, &yaw);
    axis.vx = effect->pos.vx - g_MagicCasterPos.vx;
    axis.vy = effect->pos.vy - g_MagicCasterPos.vy;
    axis.vz = effect->pos.vz - g_MagicCasterPos.vz;
    view.vx = g_BattleCameraPos.vx - g_MagicCasterPos.vx;
    view.vy = g_BattleCameraPos.vy - g_MagicCasterPos.vy;
    view.vz = g_BattleCameraPos.vz - g_MagicCasterPos.vz;
    value = (axis.vx * view.vx + axis.vy * view.vy + axis.vz * view.vz) >> 12;
    nearest = g_MagicCasterPos;
    nearest.vx += (value * direction.vx) >> 12;
    nearest.vy += (value * direction.vy) >> 12;
    nearest.vz += (value * direction.vz) >> 12;
    view.vx = g_BattleCameraPos.vx - nearest.vx;
    view.vy = g_BattleCameraPos.vy - nearest.vy;
    view.vz = g_BattleCameraPos.vz - nearest.vz;
    VectorNormal(&view, &view);
    value = MagicGetRotationAxis(&g_MagicBeamFace, &view, &axis);
    OuterProduct12(&direction, &view, &axis);
    if (axis.vy > 0) {
        value = -value;
    }
    rotation.vx = 0x400;
    rotation.vy = 0;
    rotation.vz = value;
    RotMatrixZYX(&rotation, &matrix);
    matrix.t[0] = g_MagicCasterPos.vx;
    matrix.t[1] = g_MagicCasterPos.vy;
    matrix.t[2] = g_MagicCasterPos.vz;
    MulMatrix2(&yaw, &matrix);
    value = SquareRoot0(distance) * 2;
    scale.vy = value + value / 3;
    scale.vx = scale.vz = effect->size;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    if (effect->frame < 4) {
        g_MagicBeamStart.frameIndex = effect->frame;
        g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicBeamStart, g_cDb->ot, 12, g_MagicPrimBuffer);
    } else {
        g_MagicBeamEnd.frameIndex = effect->frame - 4;
        g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicBeamEnd, g_cDb->ot, 12, g_MagicPrimBuffer);
    }
    if (effect->frame >= 8) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicDrawSmoke(void) {
    MagicSparkEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    MATRIX matrix;
    VECTOR scale;

    g_MagicSmokeSprite.frameIndex = effect->frame;
    g_MagicSmokeSprite.color.r = g_MagicSmokeSprite.color.g = g_MagicSmokeSprite.color.b = effect->growth;
    rotation.vx = 0;
    rotation.vy = effect->velocity.vx;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    scale.vx = scale.vy = scale.vz = effect->size;
    ScaleMatrix(&matrix, &scale);
    BattleSetMatrixPosition(&effect->pos, -(effect->size >> 1), &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSmokeSprite, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 3) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicDrawMist(void) {
    MagicSparkEffect* effect = CURRENT_EFFECT;

    g_MagicMistSprite.frameIndex = effect->frame;
    g_MagicMistSprite.color.r = g_MagicMistSprite.color.g = g_MagicMistSprite.color.b = effect->growth;
    BattleSetBillboardMatrix(&effect->pos, effect->size, -(effect->size >> 2));
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicMistSprite, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 7) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

// The original passes `effect`, but the function does not use it.
void MagicAddSmoke(MagicSparkEffect* effect, s32 count) {
    MagicSparkEffect* smoke;
    s32 radius;
    s32 size;
    s32 smokeSize;
    s32 mistSize;
    s32 i;

    BattleGetPartPosition(g_MagicCaster, g_BattleModels[g_MagicCaster].boneIndices[0], &g_MagicCasterPos);
    radius = g_MagicCasterPos.pad = g_BattleModels[g_MagicCaster].collisionRadius;
    smokeSize = (radius << 12) / 430;
    mistSize = (radius << 12) / 350;
    size = radius * 2;
    for (i = 0; i < count; i++) {
        smoke = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSmoke)];
        smoke->pos = g_MagicCasterPos;
        smoke->pos.vx += rand() % size - radius;
        smoke->pos.vy += rand() % size - radius;
        smoke->pos.vz += rand() % size - radius;
        smoke->velocity.vx = rand() % 2 << 11;
        smoke->size = (smokeSize * (rand() % 3584 + 0x500)) >> 12;
        smoke->growth = rand() % 64 + 80;
    }
    radius += 0x90;
    size = radius * 2;
    for (i = 0; i < count >> 1; i++) {
        smoke = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawMist)];
        smoke->pos = g_MagicCasterPos;
        smoke->pos.vx += rand() % size - radius;
        smoke->pos.vy += rand() % size - radius;
        smoke->pos.vz += rand() % size - radius;
        smoke->size = (mistSize * (rand() % 3072 + 0x500)) >> 12;
        smoke->growth = rand() % 80 + 64;
    }
}

void MagicUpdate(void) {
    MagicSparkEffect* effect;
    MagicSparkEffect* child;
    VECTOR direction;
    VECTOR axis;
    MATRIX matrix;
    s32 value;
    s32 height;
    s32 scale;
    s32 size;
    s32 i;

    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    if (effect->frame < 16) {
        if (effect->frame % 3 == 1) {
            MagicAddSmoke(effect, 1);
        }
    } else if (effect->frame < 25) {
        if (effect->frame & 1) {
            MagicAddSmoke(effect, 1);
        }
    } else if (effect->frame < 38) {
        MagicAddSmoke(effect, 1);
    } else if (effect->frame < 63) {
        MagicAddSmoke(effect, 2);
    } else if (effect->frame < 65) {
        MagicAddSmoke(effect, 1);
    } else if (effect->frame < 80) {
        if (effect->frame & 1) {
            MagicAddSmoke(effect, 1);
        }
    } else {
        if (effect->frame % 3 == 1) {
            MagicAddSmoke(effect, 1);
        }
    }
    if (effect->frame == 6) {
        BattleAkaoCommand(AKAO_PLAY_SLOT2, BattlePositionToStereoPan(&g_MagicCasterPos), 0x183);
    } else if (effect->frame == 38) {
        BattleAkaoCommand(AKAO_PLAY_SLOT1, AKAO_PAN_CENTER, 0x176);
    } else if (effect->frame == 65) {
        BattleAkaoCommand(AKAO_PLAY_SLOT2, BattlePositionToStereoPan(&g_MagicCasterPos), 0);
    }
    // `i` is not read again, but the original computes a whole remainder here, not a test of two bits.
    if (effect->frame >= 37 && effect->frame < 57 && (i = (effect->frame + 1) % 4) == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawGlow)];
        child->pos = g_MagicCasterPos;
        child->size = 0;
        child->growth = (g_MagicCasterPos.pad << 12) / 900;
    }
    if (effect->frame >= 40 && effect->frame < 56) {
        value = effect->size;
        height = effect->growth;
        size = value * 2;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBeam)];
        child->pos = effect->pos;
        child->pos.vx += rand() % size - value;
        child->pos.vy += rand() % (height * 2) - height;
        value = value / 3 * 2;
        size = value * 2;
        child->pos.vz += rand() % size - value;
        value = 0x1800;
        size = rand() % 4608 + 0xE00;
        child->size = (size * value) >> 12;
    }
    if (effect->frame >= 40 && effect->frame < 56) {
        value = effect->size;
        height = effect->growth;
        size = value * 2;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawThread)];
        child->pos = effect->pos;
        child->pos.vx += rand() % size - value;
        child->pos.vy += rand() % (height * 2) - height;
        value = value / 3 * 2;
        size = value * 2;
        child->pos.vz += rand() % size - value;
        child->pos.pad = rand() % 32 + 16;
        direction.vx = child->pos.vx - g_MagicCasterPos.vx;
        direction.vy = child->pos.vy - g_MagicCasterPos.vy;
        direction.vz = child->pos.vz - g_MagicCasterPos.vz;
        value = SquareRoot0(VectorNormal(&direction, &direction)) / 3;
        child->pos.vx += (value * direction.vx) >> 12;
        child->pos.vy += (value * direction.vy) >> 12;
        child->pos.vz += (value * direction.vz) >> 12;
        child->size = 8;
        child->growth = (rand() % 420 + 240) * 2;
        direction.vx = -child->pos.vy - child->pos.vz;
        direction.vy = child->pos.vx - child->pos.vz;
        direction.vz = child->pos.vx + child->pos.vy;
        VectorNormal(&direction, &direction);
        value = rand() % 0x1000;
        MagicRotateAboutAxis(value, &matrix, &axis);
        ApplyMatrixLV(&matrix, &direction, &direction);
        child->velocity.vx = direction.vx;
        child->velocity.vy = direction.vy;
        child->velocity.vz = direction.vz;
        child->step = rand() % 8 + 10;
        child->growth /= child->step;
    }
    if (effect->frame >= 42 && effect->frame < 61) {
        value = effect->size;
        height = effect->growth;
        size = value * 2;
        scale = 0x1CCC;
        for (i = 0; i < 2; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlash)];
            child->pos = effect->pos;
            child->pos.vx += rand() % size - value;
            child->pos.vy += rand() % (height * 2) - height;
            child->pos.vz += rand() % size - value;
            child->size = (scale * (rand() % 0x1000 + 0x200)) >> 12;
            child->step = 0;
        }
        value = 32;
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((1 << i) & g_MagicTargets) {
                if (g_MagicShakes[i].count & 1) {
                    size = value;
                } else {
                    size = -value;
                }
                if (g_MagicShakes[i].phase & 1) {
                    size = -size;
                }
                g_BattleModels[i].rootTrans.vx = g_MagicSavedTrans[i].vx + size;
                g_MagicShakes[i].count++;
            }
        }
    }
    if (effect->frame < 8) {
        g_BattleStageFarColor.r = g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
        size = effect->frame * 320;
    } else if (effect->frame >= 72) {
        size = 0xA00 - (effect->frame - 72) * 320;
    } else {
        size = 0xA00;
    }
    if (effect->frame == 75) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((1 << i) & g_MagicTargets) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (effect->frame >= 80) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((1 << i) & g_MagicTargets) {
                g_BattleModels[i].rootTrans = g_MagicSavedTrans[i];
            }
        }
        size = 0;
        effect->startFrame = EFFECT_DONE;
    }
    SET_STAGE_FADE(size);
    effect->frame++;
}

void MagicBegin(void) {
    MagicSparkEffect* effect;
    s32 i;

    effect = CURRENT_EFFECT;
    effect->startFrame = EFFECT_DONE;
    BattleGetPartPosition(g_MagicCaster, g_BattleModels[g_MagicCaster].boneIndices[0], &g_MagicCasterPos);
    g_MagicCasterPos.pad = g_BattleModels[g_MagicCaster].collisionRadius;
    effect = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdate)];
    BattleEntityGetCenter(g_MagicTargets, &effect->pos);
    effect->pos.vy = -864;
    effect->size = 0xD80;
    effect->growth = 0x5A0;
    effect->step = 0;
    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
        if ((1 << i) & g_MagicTargets) {
            g_MagicSavedTrans[i] = g_BattleModels[i].rootTrans;
            g_MagicShakes[i].phase = rand();
            g_MagicShakes[i].count = 0;
        }
    }
}

void MagicStart(s32 targets, s32 caster) {
    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicBegin);
    g_MagicTargets = targets;
    g_MagicCaster = caster;
}
