//! PSYQ=3.3 CC1=2.6.3
#include "hyper.h"

#define PETAL_GROW_FRAMES 20 // then it fades

extern SpriteRenderDesc g_MagicSpark;
extern s32 g_MagicSparkFrames;
extern SVECTOR g_MagicRingAngles;
extern ModelRenderDesc g_MagicRing;
extern s32* g_MagicRingModels[2];
extern ModelRenderDesc g_MagicPetal;
extern VECTOR g_MagicPetalScale;
extern ModelRenderDesc g_MagicShards;
extern VECTOR g_MagicShardsScale;
extern SVECTOR g_MagicShardsAngles;

MATRIX* RotMatrixX(long r, MATRIX* m);

void MagicDrawSpark(void) {
    MagicBottleEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x2000, 0);
    g_MagicSpark.frameIndex = effect->frame;
    g_BattlePrim = BattleSpriteAnimAdd(&g_MagicSpark, g_cDb->ot, 12, g_BattlePrim);
    if (!g_BattlePaused) {
        effect->pos.vx += effect->angles.vx;
        effect->pos.vy += effect->angles.vy;
        effect->pos.vz += effect->angles.vz;
        effect->frame++;
        if (effect->frame == g_MagicSparkFrames) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawRing(void) {
    MATRIX world;
    MATRIX view;
    VECTOR scale;
    MagicBottleEffect* effect = CURRENT_EFFECT;

    RotMatrix(&g_MagicRingAngles, &world);
    scale.vx = scale.vy = scale.vz = effect->frame * 1200;
    ScaleMatrix(&world, &scale);
    world.t[0] = effect->pos.vx;
    world.t[1] = effect->pos.vy;
    world.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &world, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicRing.color = effect->frame * 200;
    g_MagicRing.model = g_MagicRingModels[effect->type];
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicRing, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->frame++;
        if (effect->frame == RING_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawPetal(void) {
    MATRIX world;
    MATRIX view;
    SVECTOR angles;
    MagicBottleEffect* effect = CURRENT_EFFECT;

    g_MagicPetal.color = effect->frame >= PETAL_GROW_FRAMES ? (effect->frame - PETAL_GROW_FRAMES) * 200 : 0;
    angles.vx = effect->angles.vx + ((rsin(effect->frame << 9) << 6) >> 12) * effect->type;
    angles.vy = effect->angles.vy;
    angles.vz = 0;
    RotMatrixYXZ(&angles, &world);
    g_MagicPetalScale.vy = effect->height;
    ScaleMatrix(&world, &g_MagicPetalScale);
    world.t[0] = effect->pos.vx;
    world.t[1] = effect->pos.vy;
    world.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &world, &view);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicPetal, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        if (effect->frame < PETAL_GROW_FRAMES) {
            effect->height += 120;
        }
        effect->angles.vy += effect->turn;
        effect->frame++;
        if (effect->frame == PETAL_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawShards(void) {
    MATRIX world;
    MATRIX spin;
    MATRIX view;
    MagicBottleEffect* effect = CURRENT_EFFECT;

    RotMatrixYXZ(&g_MagicShardsAngles, &world);
    ScaleMatrix(&world, &g_MagicShardsScale);
    world.t[0] = effect->pos.vx;
    world.t[1] = effect->pos.vy;
    world.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &world, &view);
    RotMatrixYXZ(&g_MagicShardsAngles, &spin);
    RotMatrixX(effect->frame << 8, &spin);
    SetFarColor(0, 0, 0);
    g_MagicShards.color = 0x80 - effect->frame * 6;
    g_MagicPrimBuffer = MagicAddScatteredPrims(&g_MagicShards, (ScatterBucket*)g_cDb->ot, 12, g_MagicPrimBuffer,
                                               g_MagicShardOffsets, &view, &spin);
    if (!g_BattlePaused) {
        MagicMoveShards();
        effect->frame++;
        if (effect->frame == SHARD_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
