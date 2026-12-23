//! PSYQ=3.3 CC1=2.7.2
#include "beam.h"

// Light gathers at the caster, then a beam reaches the target and bursts there.
typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the glow, vx: size, vy: how fast it shrinks. Of a flash, vx: size
    s16 size;         // of a flash: the frames to wait
    s16 pad16[5];
} MagicBeamEffect;

#define BEAM_MODEL ((ModelRenderDesc*)0x1F800000)
#define BEAM_LENGTH 1525
#define FIRST_BONE(slot) g_BattleModels[slot].boneIndices[0]

extern MagicBeamEffect g_BattleEffectSlots[];
extern SpriteRenderDesc g_MagicSpark;
extern SpriteRenderDesc g_MagicFlash;
extern s32 g_MagicBeamWhite[];
extern s32 g_MagicBeamOrange[];
extern s32 g_MagicGlowWhite[];
extern s32 g_MagicGlowOrange[];
extern VECTOR g_MagicUp;
extern VECTOR g_MagicForward;
extern s32 g_MagicTargets;
extern s32 g_MagicFirstTarget;
extern s32 g_MagicCaster;
extern SVECTOR g_MagicTargetPos; // pad: the target's radius
extern SVECTOR g_MagicCasterPos; // pad: the caster's
extern VECTOR g_MagicDirection;
extern SVECTOR g_BattleCameraPos;
extern s32* g_MagicPageTask;
extern u_long g_MagicTexture[];

void MagicSelectPage(void);
s32 MagicGetRotationAxis(VECTOR* from, VECTOR* to, VECTOR* axis);
void MagicRotateAboutAxis(s32 angle, MATRIX* matrix, VECTOR* axis);

void MagicDrawSpark(void) {
    MagicBeamEffect* effect = CURRENT_EFFECT;
    u8 level;

    if (effect->frame >= 10) {
        level = 0x80 - (effect->frame - 10) * 21;
    } else {
        level = 0x80;
    }
    g_MagicSpark.color.r = g_MagicSpark.color.g = g_MagicSpark.color.b = level;
    BattleSetBillboardMatrix(&effect->pos, effect->size, -(effect->size >> 3));
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSpark, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 16) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->velocity.vx -= effect->velocity.vx >> 3;
        effect->velocity.vy += effect->velocity.vy >> 3;
        effect->velocity.vz -= effect->velocity.vz >> 3;
        effect->frame++;
    }
}

void MagicDrawFlash(void) {
    MagicBeamEffect* effect = CURRENT_EFFECT;

    if (effect->size > 0) {
        if (!g_BattlePaused) {
            effect->size--;
        }
        return;
    }
    if (g_MagicOrange) {
        g_MagicFlash.color.r = 0x80;
        g_MagicFlash.color.g = 0x70;
        g_MagicFlash.color.b = 0x20;
    } else {
        g_MagicFlash.color.r = 0x80;
        g_MagicFlash.color.g = 0x80;
        g_MagicFlash.color.b = 0x80;
    }
    g_MagicFlash.frameIndex = effect->frame;
    BattleSetBillboardMatrix(&effect->pos, effect->velocity.vx, -(effect->velocity.vx >> 3));
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicFlash, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 15) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

// The model is flat, so it is rolled about its length to face the camera.
void MagicDrawBeam(void) {
    MagicBeamEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    SVECTOR nearest;
    MATRIX roll;
    MATRIX aim;
    VECTOR scale;
    VECTOR level;
    VECTOR direction;
    VECTOR toCamera;
    VECTOR axis;
    s32* model;
    s32 squared;
    s32 value;

    level.vx = g_MagicTargetPos.vx - g_MagicCasterPos.vx;
    level.vy = 0;
    level.vz = g_MagicTargetPos.vz - g_MagicCasterPos.vz;
    VectorNormal(&level, &level);
    MagicRotateAboutAxis(MagicGetRotationAxis(&g_MagicForward, &level, &direction), &aim, &direction);
    direction.vx = g_MagicTargetPos.vx - g_MagicCasterPos.vx;
    direction.vy = g_MagicTargetPos.vy - g_MagicCasterPos.vy;
    direction.vz = g_MagicTargetPos.vz - g_MagicCasterPos.vz;
    squared = VectorNormal(&direction, &direction);
    MagicRotateAboutAxis(MagicGetRotationAxis(&level, &direction, &toCamera), &roll, &toCamera);
    MulMatrix2(&roll, &aim);
    axis.vx = g_MagicTargetPos.vx - g_MagicCasterPos.vx;
    axis.vy = g_MagicTargetPos.vy - g_MagicCasterPos.vy;
    axis.vz = g_MagicTargetPos.vz - g_MagicCasterPos.vz;
    toCamera.vx = g_BattleCameraPos.vx - g_MagicCasterPos.vx;
    toCamera.vy = g_BattleCameraPos.vy - g_MagicCasterPos.vy;
    toCamera.vz = g_BattleCameraPos.vz - g_MagicCasterPos.vz;
    value = (axis.vx * toCamera.vx + axis.vy * toCamera.vy + axis.vz * toCamera.vz) >> 12;
    nearest = g_MagicCasterPos;
    nearest.vx += (value * direction.vx) >> 12;
    nearest.vy += (value * direction.vy) >> 12;
    nearest.vz += (value * direction.vz) >> 12;
    toCamera.vx = g_BattleCameraPos.vx - nearest.vx;
    toCamera.vy = g_BattleCameraPos.vy - nearest.vy;
    toCamera.vz = g_BattleCameraPos.vz - nearest.vz;
    VectorNormal(&toCamera, &toCamera);
    value = MagicGetRotationAxis(&g_MagicUp, &toCamera, &axis);
    OuterProduct12(&direction, &toCamera, &axis);
    if (axis.vy > 0) {
        value = -value;
    }
    rotation.vx = value;
    rotation.vy = 0;
    rotation.vz = 0;
    RotMatrix(&rotation, &roll);
    roll.t[0] = g_MagicCasterPos.vx;
    roll.t[1] = g_MagicCasterPos.vy;
    roll.t[2] = g_MagicCasterPos.vz;
    MulMatrix2(&aim, &roll);
    value = (SquareRoot0(squared) << 12) / BEAM_LENGTH;
    if (effect->frame < 3) {
        value = value / 3 * effect->frame;
    }
    scale.vx = value;
    scale.vy = scale.vz = effect->velocity.vx;
    ScaleMatrix(&roll, &scale);
    CompMatrix(&g_BattleWorldView.m, &roll, &roll);
    SetRotMatrix(&roll);
    SetTransMatrix(&roll);
    model = g_MagicBeamWhite;
    if (g_MagicOrange) {
        model = g_MagicBeamOrange;
    }
    BEAM_MODEL->model = model;
    BEAM_MODEL->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
    BEAM_MODEL->uvOffset = 0;
    BEAM_MODEL->color = 0;
    BEAM_MODEL->tpage = 0;
    BEAM_MODEL->clut = 0;
    if (effect->frame >= 4) {
        BEAM_MODEL->color = (effect->frame - 4) * 0x2AA;
    }
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(BEAM_MODEL, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 10) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicDrawGlow(void) {
    MagicBeamEffect* effect = CURRENT_EFFECT;
    MATRIX unused[2]; // the original reserves this space
    SVECTOR unusedToo; // the original reserves this space
    ModelRenderDesc* desc = BEAM_MODEL;
    s32* model;

    BattleSetBillboardMatrix(&g_MagicCasterPos, effect->velocity.vx, -(effect->velocity.vx >> 3));
    model = g_MagicGlowWhite;
    if (g_MagicOrange) {
        model = g_MagicGlowOrange;
    }
    desc->model = model;
    BEAM_MODEL->flags = MODEL_DEPTH_CUE | MODEL_SEMI_TRANS;
    BEAM_MODEL->uvOffset = 0;
    BEAM_MODEL->color = 0;
    BEAM_MODEL->tpage = 0;
    BEAM_MODEL->clut = 0;
    if (effect->frame < 6) {
        BEAM_MODEL->color = 0x1000 - effect->frame * 0x2AA;
    } else if (effect->frame >= 10) {
        BEAM_MODEL->color = (effect->frame - 10) * 0x2AA;
    }
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(desc, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 16) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        if (effect->frame < 6) {
            effect->velocity.vx -= effect->velocity.vy;
            effect->velocity.vy -= effect->velocity.vy / 9;
        }
        effect->frame++;
    }
}

void MagicUpdateAttack(void) {
    MagicBeamEffect* effect;
    MagicBeamEffect* child;
    MagicBeamEffect* spark;
    s32 angle;
    s32 distance;
    s32 size;
    s32 i;

    BattleGetPartPosition(g_MagicCaster, FIRST_BONE(g_MagicCaster), &g_MagicCasterPos);
    g_MagicCasterPos.pad = g_BattleModels[g_MagicCaster].collisionRadius + 0x100;
    g_MagicDirection.vx = g_MagicTargetPos.vx - g_MagicCasterPos.vx;
    g_MagicDirection.vy = g_MagicTargetPos.vy - g_MagicCasterPos.vy;
    g_MagicDirection.vz = g_MagicTargetPos.vz - g_MagicCasterPos.vz;
    VectorNormal(&g_MagicDirection, &g_MagicDirection);
    if (g_BattlePaused) {
        return;
    }
    effect = CURRENT_EFFECT;
    if (effect->frame == 1) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawGlow)];
        child->velocity.vx = 0x6000;
        child->velocity.vy = 0x1333;
    }
    if (effect->frame == 6) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBeam)];
        child->velocity.vx = 0x666;
    }
    if (effect->frame == 16) {
        size = 0x2440;
        for (i = 0; i < 3; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawFlash)];
            child->pos = g_MagicTargetPos;
            child->pos.vx += 400 - rand() % 800;
            child->pos.vy += 400 - rand() % 800;
            child->pos.vz += 400 - rand() % 800;
            angle = rand() % 2560 + 0xC00;
            child->velocity.vx = (size * angle) >> 12;
            child->size = rand() % 6;
        }
    }
    if (effect->frame >= 18 && effect->frame < 22) {
        size = 0x666;
        for (i = 0; i < 10; i++) {
            spark = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawSpark)];
            angle = rand() % 0x1000;
            distance = (g_MagicTargetPos.pad >> 1) + rand() % 100;
            spark->pos.vx = g_MagicTargetPos.vx + ((rcos(angle) * distance) >> 12);
            spark->pos.vy = g_MagicTargetPos.vy + (30 + rand() % 180);
            spark->pos.vz = g_MagicTargetPos.vz + ((rsin(angle) * distance) >> 12);
            distance = rand() % 180 + 50;
            spark->velocity.vx = (rcos(angle) * distance) >> 12;
            spark->velocity.vy = -(rand() % 60 + 20);
            spark->velocity.vz = (rsin(angle) * distance) >> 12;
            angle = rand() % 2560 + 0x800;
            spark->size = (size * angle) >> 12;
        }
    }
    if (effect->frame == 7) {
        BattleAkaoCommand(AKAO_PLAY_SOUND, BattlePositionToStereoPan(&g_MagicCasterPos), 0x241);
    }
    if (effect->frame == 16) {
        BattleAkaoCommand(AKAO_PLAY_TWO_SOUNDS, BattlePositionToStereoPan(&g_MagicTargetPos), 0x1D2, 0x1D2);
    }
    if (effect->frame == 26) {
        BattleQueueTargetImpact(g_MagicFirstTarget);
    }
    if (effect->frame >= 40) {
        effect->startFrame = EFFECT_DONE;
    }
    effect->frame++;
}

void MagicBeginAttack(void) {
    SVECTOR unused; // the original reserves this space

    g_BattleEffectSlots[g_BattleEffectCursor].startFrame = EFFECT_DONE;
    g_BattleEffectSlots[BattleEffectRegister(MagicUpdateAttack)].size = 0;
    BattleGetPartPosition(g_MagicFirstTarget, FIRST_BONE(g_MagicFirstTarget), &g_MagicTargetPos);
    g_MagicTargetPos.pad = g_BattleModels[g_MagicFirstTarget].collisionRadius + 0x100;
}

void MagicStart(s32 targets, s32 caster) {
    s32 count;
    s32 i;

    g_MagicPageTask = (s32*)&g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicBeginAttack);
    g_MagicTargets = targets;
    for (i = 0, count = 0; i < 10; i++) {
        if ((targets >> i) & 1) {
            if (++count == 1) {
                g_MagicFirstTarget = i;
            }
        }
    }
    g_MagicCaster = caster;
}
