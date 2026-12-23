//! PSYQ=3.3 CC1=2.6.3
#define FLIGHT_FRAMES 20
#include "napalm.h"

extern SpriteRenderDesc g_MagicPuff;
extern SpriteAnim* g_MagicPuffAnims[4];
extern s16 g_MagicPuffSizes[4];
extern SpriteRenderDesc g_MagicDust;
extern s32 g_MagicDustFrames;
extern VECTOR g_MagicMissileScale;
extern ModelRenderDesc g_MagicMissile;
extern SVECTOR g_MagicMissileAngles;
extern SpriteRenderDesc g_MagicFlame;

void MulMatrix0(MATRIX* m0, MATRIX* m1, MATRIX* m2);

void MagicDrawPuff(void) {
    MagicNapalmEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, g_MagicPuffSizes[effect->type], 0);
    g_MagicPuff.frameIndex = effect->frame;
    g_MagicPuff.frames = g_MagicPuffAnims[effect->type];
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicPuff, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->type <= PUFF_LAUNCH) {
            effect->pos.vx += effect->velocity.vx;
            effect->pos.vy += effect->velocity.vy;
            effect->pos.vz += effect->velocity.vz;
        }
        effect->frame++;
        if (effect->frame == g_MagicPuffAnims[effect->type]->frameCount) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawDust(void) {
    MagicNapalmEffect* effect = CURRENT_DETACHED;

    BattleSetBillboardMatrix(&effect->pos, 0x1800, 0);
    g_MagicDust.frameIndex = effect->frame;
    g_MagicDust.color.r = g_MagicDust.color.g = g_MagicDust.color.b = 0x40 - effect->frame * 4;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicDust, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame >= g_MagicDustFrames) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// A spark that is thrown up and leaves puffs behind.
void MagicUpdateSpark(void) {
    MagicNapalmEffect* effect = CURRENT_EFFECT;
    MagicNapalmEffect* puff;

    if (!g_BattlePaused) {
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->velocity.vy += 40;
        puff = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPuff)];
        puff->pos.vx = effect->pos.vx;
        puff->pos.vy = effect->pos.vy;
        puff->pos.vz = effect->pos.vz;
        puff->velocity.vx = effect->velocity.vx >> 1;
        puff->velocity.vy = effect->velocity.vy >> 1;
        puff->velocity.vz = effect->velocity.vz >> 1;
        puff->type = PUFF_SPARK;
        effect->frame++;
        if (effect->frame == 10) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// The missile with its flame. It rises, falls on the target and leaves a trail of smoke.
void MagicDrawMissile(void) {
    MATRIX heading;
    MATRIX world;
    MATRIX view;
    MagicNapalmEffect* effect = CURRENT_EFFECT;
    MagicNapalmEffect* puff;

    BattleMatrixFromDirection(&effect->velocity, &heading);
    RotMatrix(&g_MagicMissileAngles, &world);
    MulMatrix0(&heading, &world, &world);
    ScaleMatrix(&world, &g_MagicMissileScale);
    world.t[0] = effect->pos.vx;
    world.t[1] = effect->pos.vy;
    world.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &world, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicMissile, g_cDb->ot, 12, g_MagicPrimBuffer);
    BattleSetBillboardMatrix(&effect->pos, 0x2000, 0);
    g_MagicFlame.frameIndex = effect->frame % 3;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicFlame, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        puff = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawPuff)];
        puff->pos.vx = effect->pos.vx;
        puff->pos.vy = effect->pos.vy;
        puff->pos.vz = effect->pos.vz;
        puff->type = PUFF_TRAIL;
        effect->pos.vx += effect->velocity.vx;
        effect->pos.vy += effect->velocity.vy;
        effect->pos.vz += effect->velocity.vz;
        effect->velocity.vy += 30;
        effect->frame++;
        if (effect->frame == FLIGHT_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
