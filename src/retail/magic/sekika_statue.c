//! PSYQ=3.3 CC1=2.6.3
#include "sekika.h"

extern SVECTOR g_MagicShardOffsets[SHARD_COUNT];
extern SVECTOR g_MagicShardVelocities[SHARD_COUNT];
extern SVECTOR g_MagicStatueAngles;
extern VECTOR g_MagicStatueScale;
extern ModelRenderDesc g_MagicStatue;
extern s32* g_MagicStatueModels[8];

MATRIX* RotMatrixX(long r, MATRIX* m);

// Sparks circle down around the target.
void MagicUpdateSparks(void) {
    MagicStoneEffect* effect = CURRENT_EFFECT;
    MagicStoneEffect* spark;
    s16 i;

    if (!g_BattlePaused) {
        effect->pos.vy += 190;
        for (i = 0; i < 3; i++) {
            spark = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawOrbitSpark)];
            spark->pos.vx = effect->pos.vx;
            spark->pos.vy = effect->pos.vy;
            spark->pos.vz = effect->pos.vz;
            spark->angle = rand() % 0x1000;
            spark->radius = (rsin(effect->frame << 7) * 800 + 400) >> 12;
        }
        effect->frame++;
        if (effect->frame == 15) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicInitShards(void) {
    s16 radius;
    s16 angle;
    s16 i;

    for (i = 0; i < SHARD_COUNT; i++) {
        radius = rand() % 180;
        angle = rand() % 0x1000;
        g_MagicShardOffsets[i].vx = g_MagicShardOffsets[i].vy = g_MagicShardOffsets[i].vz = 0;
        g_MagicShardVelocities[i].vx = (rcos(angle) * radius) >> 12;
        g_MagicShardVelocities[i].vz = (rsin(angle) * radius) >> 12;
        g_MagicShardVelocities[i].vy = -rand() % 100 - 100;
    }
}

// The shards fly up, fall and bounce at the height they started from.
void MagicMoveShards(void) {
    s16 i;

    for (i = 0; i < SHARD_COUNT; i++) {
        g_MagicShardOffsets[i].vx += g_MagicShardVelocities[i].vx;
        g_MagicShardOffsets[i].vy += g_MagicShardVelocities[i].vy;
        g_MagicShardOffsets[i].vz += g_MagicShardVelocities[i].vz;
        g_MagicShardVelocities[i].vy += 20;
        if (g_MagicShardOffsets[i].vy > 0) {
            g_MagicShardOffsets[i].vy = 0;
            g_MagicShardVelocities[i].vy = -g_MagicShardVelocities[i].vy;
        }
    }
}

// The target turns to stone, and the stone breaks.
void MagicDrawStatue(void) {
    MATRIX view;
    MATRIX spin;
    MagicStoneEffect* effect = CURRENT_EFFECT;
    MagicStoneEffect* dust;
    s16 angle;
    s16 speed;
    s16 i;

    RotMatrixYXZ(&g_MagicStatueAngles, &view);
    ScaleMatrix(&view, &g_MagicStatueScale);
    view.t[0] = effect->pos.vx;
    view.t[1] = effect->pos.vy;
    view.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &view, &view);
    if (effect->frame < BREAK_FRAME) {
        SetRotMatrix(&view);
        SetTransMatrix(&view);
        g_MagicStatue.model = g_MagicStatueModels[effect->frame < 16 ? effect->frame >> 1 : 7];
        g_MagicPrimBuffer = BattleModelAddPrims(&g_MagicStatue, g_cDb->ot, 12, g_MagicPrimBuffer);
    } else {
        g_MagicStatue.color = 0x80 - (effect->frame - BREAK_FRAME) * 8;
        RotMatrixYXZ(&g_MagicStatueAngles, &spin);
        RotMatrixX((effect->frame - BREAK_FRAME) << 8, &spin);
        g_MagicPrimBuffer = MagicAddScatteredPrims(&g_MagicStatue, (ScatterBucket*)g_cDb->ot, 12, g_MagicPrimBuffer,
                                                   g_MagicShardOffsets, &view, &spin);
    }
    if (!g_BattlePaused) {
        if (effect->frame == BREAK_FRAME) {
            for (i = 0; i < 24; i++) {
                dust = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawDust)];
                dust->pos.vx = effect->pos.vx;
                dust->pos.vy = effect->pos.vy;
                dust->pos.vz = effect->pos.vz;
                angle = rand() % 0x1000;
                speed = rand() % 400;
                dust->velocity.vx = rcos(angle) * speed >> 12;
                dust->velocity.vz = rsin(angle) * speed >> 12;
                dust->velocity.vy = -rand() % 400;
            }
        }
        if (effect->frame >= BREAK_FRAME) {
            MagicMoveShards();
        }
        effect->frame++;
        if (effect->frame == 45) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
