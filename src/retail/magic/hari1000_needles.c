//! PSYQ=3.3 CC1=2.6.3
#include "hari1000.h"

#define NEEDLE_COUNT 30
#define FLIGHT_FRAMES 8

extern s32 g_MagicNeedleModel[];
extern VECTOR g_MagicNeedleScale;
extern u8 g_BattleHitActor;

// Flies to the target, bounces off it, tumbles and fades.
void MagicDrawNeedle(void) {
    MATRIX matrix;
    MATRIX view;
    ModelRenderDesc desc = {g_MagicNeedleModel, 0, 0, 0x80, 0x20, 0};
    SVECTOR rotation;
    MagicNeedleEffect* effect = CURRENT_EFFECT;
    s16 angle;
    s16 speed;

    rotation.vx = effect->angle;
    rotation.vy = effect->yaw;
    rotation.vz = 0;
    RotMatrixYXZ(&rotation, &matrix);
    ScaleMatrix(&matrix, &g_MagicNeedleScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    if (effect->frame >= 18) {
        desc.color = (26 - effect->frame) << 4;
        desc.flags = MODEL_SEMI_TRANS;
    }
    g_MagicPrimBuffer = BattleModelAddPrims(&desc, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->frame == FLIGHT_FRAMES) {
            angle = rand() & 0xFFF;
            speed = rand() % 16;
            effect->velocity.vx = (rcos(angle) * speed) >> 8;
            effect->velocity.vz = (rsin(angle) * speed) >> 8;
            MagicRandomOffset(-0x100, 50, &effect->velocity);
            effect->angle = rand() % 0x1000;
            effect->yaw = rand() % 0x1000;
        }
        if (effect->frame > FLIGHT_FRAMES) {
            effect->angle += 0x80;
            effect->velocity.vy += 32;
        }
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        if (++effect->frame == 26) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicUpdatePath(void) {
    MagicNeedleEffect* effect = CURRENT_EFFECT;
    MagicNeedleEffect* child;
    SVECTOR rotation;
    SVECTOR offset;
    SVECTOR step;
    MATRIX matrix;
    s32 flag;
    s16 angle;
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        rotation.vy = ratan2(effect->velocity.vx - effect->pos.vx, effect->velocity.vz - effect->pos.vz);
        rotation.vx = rotation.vz = 0;
        RotMatrixYXZ(&rotation, &matrix);
        matrix.t[0] = matrix.t[1] = matrix.t[2] = 0;
        SetRotMatrix(&matrix);
        SetTransMatrix(&matrix);
        step.vx = (effect->velocity.vx - effect->pos.vx) / FLIGHT_FRAMES;
        step.vy = (effect->velocity.vy - effect->pos.vy) / FLIGHT_FRAMES;
        step.vz = (effect->velocity.vz - effect->pos.vz) / FLIGHT_FRAMES;
        for (i = 0; i < NEEDLE_COUNT; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawNeedle)];
            angle = rand() & 0xFFF;
            offset.vx = (rcos(angle) * i / NEEDLE_COUNT * 320) >> 12;
            offset.vy = (rsin(angle) * i / NEEDLE_COUNT * 320) >> 12;
            offset.vz = rand() % (rcos(i * 0x400 / NEEDLE_COUNT) / 6);
            offset.vz = (rand() & 1) ? offset.vz : -offset.vz;
            RotTransSV(&offset, &offset, (long*)&flag);
            child->pos.vx = effect->pos.vx + offset.vx;
            child->pos.vy = effect->pos.vy + offset.vy;
            child->pos.vz = effect->pos.vz + offset.vz;
            child->velocity.vx = step.vx;
            child->velocity.vy = step.vy;
            child->velocity.vz = step.vz;
            child->yaw = rotation.vy;
            child->angle = -0x400;
        }
    }
    if (effect->frame == FLIGHT_FRAMES) {
        BattleQueueTargetImpact(effect->picture);
    }
    if (effect->frame >= 9 && effect->frame < 12) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPuff)];
        BattleGetPartPosition(effect->picture, g_BattleModels[g_BattleHitActor].boneIndices[0], &child->pos);
        child->pos.vx += rand() % 1000 - 500;
        child->pos.vy += rand() % 1000 - 500;
        child->pos.vz += rand() % 1000 - 500;
        child->scale = 0x3000;
        child->depth = -g_BattleModels[g_BattleHitActor].collisionRadius;
    }
    if (++effect->frame == 40) {
        effect->startFrame = EFFECT_DONE;
    }
}
