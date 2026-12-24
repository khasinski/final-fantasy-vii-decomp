//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define FLIGHT_FRAMES 20
#define LAUNCH_FRAMES 6 // it drops at first, then the engine starts
#define PATH_FRAMES 40
#define SMOKE_COUNT 12
#define SPARK_COUNT 10

typedef struct {
    s16 startFrame;
    s16 frame;
    SVECTOR pos;
    SVECTOR velocity; // of the attack: where the target is
    s16 yaw;
    s16 pad16[2];
    s16 fall;
    s16 target;
    s16 pad1E;
} MagicMissileEffect;

extern MagicMissileEffect g_BattleEffectSlots[];
extern VECTOR g_MagicMissileScale;
extern ModelRenderDesc g_MagicMissile;
extern s32 g_MagicFlameFrameCount; // of its animation
extern SpriteRenderDesc g_MagicFlame;
extern SpriteRenderDesc g_MagicSmoke;

// The missile with its flame, the smoke behind it and sparks around it.
void MagicDrawMissile(void) {
    MATRIX matrix;
    MATRIX view;
    SVECTOR rotation;
    SVECTOR tail;
    SVECTOR pos;
    SVECTOR step;
    s32 flag;
    s32 p;
    MagicMissileEffect* effect = CURRENT_EFFECT;
    TILE_1* prim;
    s32 otz;
    s16 i;

    rotation.vx = -0x400;
    rotation.vy = -0x400;
    rotation.vz = 0;
    RotMatrix(&rotation, &matrix);
    RotMatrixY(effect->yaw, &matrix);
    ScaleMatrix(&matrix, &g_MagicMissileScale);
    matrix.t[0] = effect->pos.vx;
    matrix.t[1] = effect->pos.vy;
    matrix.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &matrix, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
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
    g_MagicFlame.frameIndex = effect->frame % g_MagicFlameFrameCount;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicFlame, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (effect->frame >= LAUNCH_FRAMES) {
        pos.vx = tail.vx;
        pos.vy = tail.vy;
        pos.vz = tail.vz;
        step.vx = (-rsin(effect->yaw) * (effect->frame % 2 * 80 + 80)) >> 12;
        step.vz = (-rcos(effect->yaw) * (effect->frame % 2 * 80 + 80)) >> 12;
        for (i = 0; i < SMOKE_COUNT; i++) {
            BattleSetBillboardMatrix(&pos, 0x2000, 0);
            g_MagicSmoke.frameIndex = i >> 1;
            g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSmoke, g_cDb->ot, 12, g_MagicPrimBuffer);
            pos.vx += step.vx;
            pos.vz += step.vz;
        }
    }
    if (!g_BattlePaused) {
        SetRotMatrix(&g_BattleWorldView.m);
        SetTransMatrix(&g_BattleWorldView.m);
        for (i = 0; i < SPARK_COUNT; i++) {
            pos.vx = tail.vx + rand() % 400 - 200;
            pos.vy = tail.vy + rand() % 400 - 200;
            pos.vz = tail.vz + rand() % 400 - 200;
            prim = g_MagicPrimBuffer;
            SetTile1(prim);
            prim->code = 0x6A; // TILE_1, semi-transparent
            otz = RotTransPers(&pos, (long*)&prim->x0, (long*)&p, (long*)&flag);
            if (otz > 0) {
                prim->r0 = 0x80;
                prim->g0 = 0x40;
                prim->b0 = 0x20;
                AddPrim(&g_cDb->ot[otz >> 2], prim);
                g_MagicPrimBuffer = prim + 1;
            }
        }
        if (effect->frame < LAUNCH_FRAMES) {
            effect->pos.vx += effect->velocity.vx >> 2;
            effect->pos.vy += (effect->velocity.vy >> 2) + effect->fall;
            effect->pos.vz += effect->velocity.vz >> 2;
            effect->fall -= 5;
        }
        if (effect->frame >= LAUNCH_FRAMES) {
            effect->pos.vx += effect->velocity.vx;
            effect->pos.vy += effect->velocity.vy - 10;
            effect->pos.vz += effect->velocity.vz;
        }
        if (++effect->frame == FLIGHT_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicUpdatePath(void) {
    MagicMissileEffect* effect = CURRENT_EFFECT;
    MagicMissileEffect* child;
    SVECTOR unused[7]; // the original reserves this space
    s16 i;

    if (g_BattlePaused) {
        return;
    }
    if (effect->frame == 0) {
        child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawMissile)];
        child->pos.vx = effect->pos.vx;
        child->pos.vy = effect->pos.vy;
        child->pos.vz = effect->pos.vz;
        child->yaw = ratan2(effect->velocity.vx - effect->pos.vx, effect->velocity.vz - effect->pos.vz);
        child->velocity.vx = (effect->velocity.vx - effect->pos.vx) / 15;
        child->velocity.vy = (effect->velocity.vy - effect->pos.vy) / 15;
        child->velocity.vz = (effect->velocity.vz - effect->pos.vz) / 15;
        child->fall = 50;
    }
    if (effect->frame == FLIGHT_FRAMES) {
        BattleQueueTargetImpact(effect->target);
    }
    if (effect->frame > FLIGHT_FRAMES && effect->frame < FLIGHT_FRAMES + 4) {
        for (i = 0; i < 2; i++) {
            child = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawImpact)];
            BattleGetPartPosition(effect->target, g_BattleModels[effect->target].boneIndices[0], &child->pos);
            child->pos.vx += rand() % 1000 - 500;
            child->pos.vy += rand() % 1000 - 500;
            child->pos.vz += rand() % 1000 - 500;
        }
    }
    if (++effect->frame == PATH_FRAMES) {
        effect->startFrame = EFFECT_DONE;
    }
}
