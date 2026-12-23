//! PSYQ=3.3 CC1=2.6.3
#include "rmissile.h"

#define SPARK_COUNT 10
#define TRAIL_LENGTH 12

extern VECTOR g_MagicMissileScale;
extern ModelRenderDesc g_MagicMissile;
extern SpriteAnim g_MagicFlameFrames;
extern SpriteRenderDesc g_MagicFlame;
extern SpriteRenderDesc g_MagicSmoke;

void MagicRandomOffset(s32 low, s32 range, SVECTOR* out);
void MagicDrawDebris(void);
void MagicDrawBlast(void);
void MagicDrawWhirl(void);

// Leaves the tube in a small arc, then lights its engine and flies on with a trail of smoke.
void MagicDrawMissile(void) {
    MATRIX matrix;
    MATRIX view;
    SVECTOR rotation;
    SVECTOR tail;
    SVECTOR puff;
    SVECTOR step;
    s32 flag;
    s32 depth;
    MagicMissileEffect* effect;
    TILE_1* spark;
    s32 z;
    s16 i;

    rotation.vx = -1024;
    rotation.vy = -1024;
    rotation.vz = 0;
    effect = CURRENT_EFFECT;
    RotMatrix(&rotation, &matrix);
    RotMatrixY(effect->yaw, &matrix);
    ScaleMatrix(&matrix, &g_MagicMissileScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicMissile, g_cDb->ot, 12, g_MagicPrimBuffer);

    rotation.vy = effect->yaw;
    rotation.vx = rotation.vz = 0;
    tail.vx = tail.vy = 0;
    tail.vz = -100;
    RotMatrixYXZ(&rotation, &matrix);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    SetRotMatrix(&matrix);
    SetTransMatrix(&matrix);
    RotTransSV(&tail, &tail, &flag);
    BattleSetBillboardMatrix(&tail, 0x2000, 0);
    g_MagicFlame.frameIndex = effect->frame % g_MagicFlameFrames.frameCount;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicFlame, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= 6) {
        puff.vx = tail.vx;
        puff.vy = tail.vy;
        puff.vz = tail.vz;
        step.vx = (-rsin(effect->yaw) * (effect->frame % 2 * 80 + 80)) >> 12;
        step.vz = (-rcos(effect->yaw) * (effect->frame % 2 * 80 + 80)) >> 12;
        for (i = 0; i < TRAIL_LENGTH; i++) {
            BattleSetBillboardMatrix(&puff, 0x2000, 0);
            g_MagicSmoke.frameIndex = i >> 1;
            g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSmoke, g_cDb->ot, 12, g_MagicPrimBuffer);
            puff.vx += step.vx;
            puff.vz += step.vz;
        }
    }
    if (!g_BattlePaused) {
        SetRotMatrix(&g_BattleWorldView.m);
        SetTransMatrix(&g_BattleWorldView.m);
        for (i = 0; i < SPARK_COUNT; i++) {
            puff.vx = tail.vx + rand() % 400 - 200;
            puff.vy = tail.vy + rand() % 400 - 200;
            puff.vz = tail.vz + rand() % 400 - 200;
            spark = g_MagicPrimBuffer;
            SetTile1(spark);
            spark->code = 0x6A;
            z = RotTransPers(&puff, (s32*)&spark->x0, &depth, &flag);
            if (z > 0) {
                spark->r0 = 128;
                spark->g0 = 64;
                spark->b0 = 32;
                AddPrim(&g_cDb->ot[z >> 2], spark);
                g_MagicPrimBuffer = spark + 1;
            }
        }
        if (effect->frame < 6) {
            effect->pos.vx += effect->velocity.vx >> 2;
            effect->pos.vy += (effect->velocity.vy >> 2) + effect->lift;
            effect->pos.vz += effect->velocity.vz >> 2;
            effect->lift -= 5;
        }
        if (effect->frame >= 6) {
            effect->pos.vx += effect->velocity.vx;
            effect->pos.vy += effect->velocity.vy - 10;
            effect->pos.vz += effect->velocity.vz;
        }
        if (++effect->frame == 20) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// Two missiles fly from the caster to the target and go off there.
void MagicUpdateAttack(void) {
    MagicMissileEffect* effect = CURRENT_EFFECT;
    MagicMissileEffect* child;
    SVECTOR unused[7]; // the original reserves this space
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame < 6 && effect->frame % 5 == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawMissile)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy - effect->frame * 30;
        child->pos.vz = effect->pos.vz;
        child->yaw = ratan2(effect->velocity.vx - effect->pos.vx, effect->velocity.vz - effect->pos.vz);
        child->velocity.vx = (effect->velocity.vx - effect->pos.vx) / 15;
        child->velocity.vy = (effect->velocity.vy - effect->pos.vy) / 15;
        child->velocity.vz = (effect->velocity.vz - effect->pos.vz) / 15;
        child->lift = 50;
        BattlePlaySoundAtActor(0x82, effect->caster, AKAO_PAN_CENTER);
    }
    if (effect->frame == 50) {
        BattleQueueTargetImpact(effect->target);
    }
    if (effect->frame == 20) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawWhirl)];
        child->pos.vx = effect->velocity.vx;
        child->pos.vy = 0;
        child->pos.vz = effect->velocity.vz;
        child->shape = 0;
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawBlast)];
        child->pos.vx = effect->velocity.vx;
        child->pos.vy = -300;
        child->pos.vz = effect->velocity.vz;
        for (i = 0; i < 20; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDebris)];
            child->pos.vx = effect->velocity.vx;
            child->pos.vz = effect->velocity.vz;
            child->pos.vy = 0;
            MagicRandomOffset(-250, 100, &child->velocity);
            child->shape = rand() % 7;
        }
        BattlePlaySoundAtActor(0x176, effect->target, AKAO_PAN_CENTER);
    }
    if (++effect->frame == 60) {
        effect->startFrame = EFFECT_DONE;
    }
}
