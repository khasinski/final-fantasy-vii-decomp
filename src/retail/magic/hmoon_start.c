//! PSYQ=3.3 CC1=2.6.3
#include "hmoon.h"

#define SWIM_IN_FRAMES 13
#define SWIM_OUT 49 // the frame in which the moon starts to swim out
#define MOON_FADE 57
#define MOON_FRAMES 65
#define DUST_START 58
#define DUST_END 61
#define STAGE_LEVEL 0x800 // of the red light
#define STAGE_FADE_OUT 62
#define ATTACK_FRAMES 70
#define MAX_CASTER_RADIUS 1900

extern SVECTOR g_BattleCameraPos;
extern VECTOR g_MagicForward;
extern u_long g_MagicTexture[];
extern s32 g_MagicTargets;
extern s32 g_MagicCaster;
extern VECTOR g_MagicToCamera;
extern MATRIX g_MagicFacing;
extern MagicMoonEffect* g_MagicPageTask;

s32 MagicGetRotationAxis(VECTOR* from, VECTOR* to, VECTOR* axis);
void MagicRotateAboutAxis(s32 angle, MATRIX* matrix, VECTOR* axis);
void MagicSelectPage(void);

void MagicDrawMoon(void) {
    MagicMoonEffect* effect = CURRENT_EFFECT;
    SVECTOR rotation;
    SVECTOR unused; // the original reserves this space
    MATRIX matrix;
    VECTOR scale;
    MagicMoonWork* work;

    rotation.vx = 0;
    rotation.vy = 0;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    MulMatrix2(&g_MagicFacing, &matrix);
    matrix.t[0] = effect->pos.vx - ((effect->size * g_MagicToCamera.vx) >> 12);
    matrix.t[1] = effect->pos.vy - ((effect->size * g_MagicToCamera.vy) >> 12);
    matrix.t[2] = effect->pos.vz - ((effect->size * g_MagicToCamera.vz) >> 12);
    scale.vx = scale.vy = scale.vz = effect->scale;
    ScaleMatrix(&matrix, &scale);
    CompMatrix(&g_BattleWorldView.m, &matrix, &matrix);
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    work = MOON_WORK;
    MOON_WORK->swayStep = 0x20;
    MOON_WORK->swayAngle = effect->frame << 7;
    if (effect->frame < SWIM_IN_FRAMES) {
        MOON_WORK->swayWidth = (rcos(effect->frame * 0x55) << 11) >> 12;
        MOON_WORK->semiTrans = 1;
    } else if (effect->frame >= SWIM_OUT) {
        MOON_WORK->swayWidth = (rsin((effect->frame - SWIM_OUT) << 6) << 11) >> 12;
        MOON_WORK->semiTrans = 1;
    } else {
        MOON_WORK->swayWidth = 0;
        MOON_WORK->semiTrans = 0;
    }
    if (effect->frame < 8) {
        work->grey = effect->frame * 12;
    } else if (effect->frame >= MOON_FADE) {
        work->grey = 0x60 - (effect->frame - MOON_FADE) * 12;
    } else {
        work->grey = 0x60;
    }
    MagicAddMoonLines(work);
    if (effect->frame >= MOON_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
    if (!g_BattlePaused) {
        effect->frame++;
    }
}

void MagicUpdateMoon(void) {
    MagicMoonEffect* effect = CURRENT_EFFECT;
    MagicMoonEffect* child;
    VECTOR direction;
    VECTOR toCamera;
    VECTOR axis;
    MATRIX tilt;
    s32 speed;
    s32 angle;
    s32 fade;
    s32 size;
    s32 i;

    direction.vx = g_BattleCameraPos.vx - effect->pos.vx;
    direction.vy = 0;
    direction.vz = g_BattleCameraPos.vz - effect->pos.vz;
    VectorNormal(&direction, &g_MagicToCamera);
    MagicRotateAboutAxis(MagicGetRotationAxis(&g_MagicForward, &g_MagicToCamera, &axis), &g_MagicFacing, &axis);
    toCamera.vx = g_BattleCameraPos.vx - effect->pos.vx;
    toCamera.vy = g_BattleCameraPos.vy - effect->pos.vy;
    toCamera.vz = g_BattleCameraPos.vz - effect->pos.vz;
    VectorNormal(&toCamera, &toCamera);
    MagicRotateAboutAxis(MagicGetRotationAxis(&g_MagicToCamera, &toCamera, &axis), &tilt, &axis);
    MulMatrix2(&tilt, &g_MagicFacing);
    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 2) {
        effect->moonSpawned = 1;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawMoon)];
        child->pos = g_BattleModels[g_MagicCaster].rootTrans;
        child->pos.vy -= 2400;
        child->size = effect->size;
        child->scale = 0xC80;
    }
    if (effect->frame >= DUST_START && effect->frame < DUST_END) {
        size = 0xC80;
        for (i = 0; i < DUST_COUNT; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDust)];
            child->pos = g_BattleModels[g_MagicCaster].rootTrans;
            angle = rand() % 4096;
            speed = rand() % 80 + 200;
            child->pos.vx += (rsin(angle) * speed) >> 12;
            child->pos.vz += (rcos(angle) * speed) >> 12;
            speed = rand() % 50 + 80;
            child->velocity.vx = (rsin(angle) * speed) >> 12;
            child->velocity.vz = (rcos(angle) * speed) >> 12;
            speed = rand() % 1536 + 0xA00;
            child->size = (size * speed) >> 12;
        }
    }
    if (effect->frame < 8) {
        g_BattleStageFarColor.r = 0x40;
        g_BattleStageFarColor.g = g_BattleStageFarColor.b = 0;
        fade = effect->frame << 8;
    } else if (effect->frame < STAGE_FADE_OUT) {
        fade = STAGE_LEVEL;
    } else {
        fade = STAGE_LEVEL - ((effect->frame - STAGE_FADE_OUT) << 8);
    }
    if (effect->frame == MOON_FRAMES) {
        for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
            if ((1 << i) & g_MagicTargets) {
                BattleQueueTargetImpact(i);
            }
        }
    }
    if (effect->frame >= ATTACK_FRAMES) {
        fade = 0;
        g_BattleStageFarColor.r = 0;
        effect->startFrame = EFFECT_DONE;
        BattleAkaoCommand(AKAO_PLAY_SLOT2, BattlePositionToStereoPan(&effect->pos), 0);
    }
    SET_STAGE_FADE(fade);
    effect->frame++;
}

void MagicStartMoon(void) {
    MagicMoonEffect* slots;
    MagicMoonEffect* effect;
    s32 radius;

    g_BattleEffectSlots[g_BattleEffectCursor].startFrame = EFFECT_DONE;
    slots = g_BattleEffectSlots;
    effect = &slots[BattleEffectRegister(MagicUpdateMoon)];
    BattleGetPartPosition(g_MagicCaster, g_BattleModels[g_MagicCaster].boneIndices[0], &effect->pos);
    radius = g_BattleModels[g_MagicCaster].collisionRadius + 0x180;
    if (radius > MAX_CASTER_RADIUS) {
        radius = MAX_CASTER_RADIUS;
    }
    effect->size = radius;
    effect->moonSpawned = 0;
    BattleAkaoCommand(AKAO_PLAY_SLOT2, BattlePositionToStereoPan(&effect->pos), 0x128);
    BattleAkaoCommand(AKAO_PLAY_SLOT1, BattlePositionToStereoPan(&effect->pos), 0x1AA);
}

void MagicStart(s32 targets, s32 caster) {
    g_MagicPageTask = &g_BattleEffectSlots[BattleEffectRegister(MagicSelectPage)];
    BattleSetLoadTimToVram(g_MagicTexture, 0, 0, 0);
    BattleEffectRegister(MagicStartMoon);
    g_MagicTargets = targets;
    g_MagicCaster = caster;
}
