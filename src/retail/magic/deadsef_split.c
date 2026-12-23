//! PSYQ=3.3 CC1=2.6.3
#include "model_prims.h"
#include "deadsef.h"

typedef struct {
    VECTOR world[4];
    s32 flag;
} MagicSplitWork;

extern MagicSplitWork* g_MagicSplitWork;

// Finds the centre of every face, and the corners as seen from there.
s32 MagicSplitModel(s32* model, s32 index) {
    ModelFacePtr face;
    s16* vertices;
    u8* pool;
    s32 count;
    s32 i;
    s32 j;

    pool = (u8*)(model + 1);
    face.list = (s16*)(pool + *model);
    count = *face.list;
    face.list += 2;
    for (i = 0; i < count; i++) {
        vertices = &face.ft3->v0;
        for (j = 0; j < 3; j++) {
            RotTrans(MODEL_VERTEX(pool, vertices[j]), &g_MagicSplitWork->world[j], (long*)&g_MagicSplitWork->flag);
        }
        g_MagicShardPos[index].vx =
            (g_MagicSplitWork->world[0].vx + g_MagicSplitWork->world[1].vx + g_MagicSplitWork->world[2].vx) / 3;
        g_MagicShardPos[index].vy =
            (g_MagicSplitWork->world[0].vy + g_MagicSplitWork->world[1].vy + g_MagicSplitWork->world[2].vy) / 3;
        g_MagicShardPos[index].vz =
            (g_MagicSplitWork->world[0].vz + g_MagicSplitWork->world[1].vz + g_MagicSplitWork->world[2].vz) / 3;
        for (j = 0; j < 3; j++) {
            g_MagicShards[index].corners[j].vx = g_MagicSplitWork->world[j].vx - g_MagicShardPos[index].vx;
            g_MagicShards[index].corners[j].vy = g_MagicSplitWork->world[j].vy - g_MagicShardPos[index].vy;
            g_MagicShards[index].corners[j].vz = g_MagicSplitWork->world[j].vz - g_MagicShardPos[index].vz;
        }
        face.ft3++;
        index++;
    }
    count = *face.list;
    face.list += 2;
    for (i = 0; i < count; i++) {
        vertices = &face.ft4->v0;
        for (j = 0; j < 4; j++) {
            RotTrans(MODEL_VERTEX(pool, vertices[j]), &g_MagicSplitWork->world[j], (long*)&g_MagicSplitWork->flag);
        }
        g_MagicShardPos[index].vx =
            (g_MagicSplitWork->world[0].vx + g_MagicSplitWork->world[1].vx +
             g_MagicSplitWork->world[2].vx + g_MagicSplitWork->world[3].vx) / 4;
        g_MagicShardPos[index].vy =
            (g_MagicSplitWork->world[0].vy + g_MagicSplitWork->world[1].vy +
             g_MagicSplitWork->world[2].vy + g_MagicSplitWork->world[3].vy) / 4;
        g_MagicShardPos[index].vz =
            (g_MagicSplitWork->world[0].vz + g_MagicSplitWork->world[1].vz +
             g_MagicSplitWork->world[2].vz + g_MagicSplitWork->world[3].vz) / 4;
        for (j = 0; j < 4; j++) {
            g_MagicShards[index].corners[j].vx = g_MagicSplitWork->world[j].vx - g_MagicShardPos[index].vx;
            g_MagicShards[index].corners[j].vy = g_MagicSplitWork->world[j].vy - g_MagicShardPos[index].vy;
            g_MagicShards[index].corners[j].vz = g_MagicSplitWork->world[j].vz - g_MagicShardPos[index].vz;
        }
        face.ft4++;
        index++;
    }
    count = *face.list;
    face.list += 2;
    for (i = 0; i < count; i++) {
        vertices = &face.g3->v0;
        for (j = 0; j < 3; j++) {
            RotTrans(MODEL_VERTEX(pool, vertices[j]), &g_MagicSplitWork->world[j], (long*)&g_MagicSplitWork->flag);
        }
        g_MagicShardPos[index].vx =
            (g_MagicSplitWork->world[0].vx + g_MagicSplitWork->world[1].vx + g_MagicSplitWork->world[2].vx) / 3;
        g_MagicShardPos[index].vy =
            (g_MagicSplitWork->world[0].vy + g_MagicSplitWork->world[1].vy + g_MagicSplitWork->world[2].vy) / 3;
        g_MagicShardPos[index].vz =
            (g_MagicSplitWork->world[0].vz + g_MagicSplitWork->world[1].vz + g_MagicSplitWork->world[2].vz) / 3;
        for (j = 0; j < 3; j++) {
            g_MagicShards[index].corners[j].vx = g_MagicSplitWork->world[j].vx - g_MagicShardPos[index].vx;
            g_MagicShards[index].corners[j].vy = g_MagicSplitWork->world[j].vy - g_MagicShardPos[index].vy;
            g_MagicShards[index].corners[j].vz = g_MagicSplitWork->world[j].vz - g_MagicShardPos[index].vz;
        }
        face.g3++;
        index++;
    }
    count = *face.list;
    face.list += 2;
    for (i = 0; i < count; i++) {
        vertices = &face.g4->v0;
        for (j = 0; j < 4; j++) {
            RotTrans(MODEL_VERTEX(pool, vertices[j]), &g_MagicSplitWork->world[j], (long*)&g_MagicSplitWork->flag);
        }
        g_MagicShardPos[index].vx =
            (g_MagicSplitWork->world[0].vx + g_MagicSplitWork->world[1].vx +
             g_MagicSplitWork->world[2].vx + g_MagicSplitWork->world[3].vx) / 4;
        g_MagicShardPos[index].vy =
            (g_MagicSplitWork->world[0].vy + g_MagicSplitWork->world[1].vy +
             g_MagicSplitWork->world[2].vy + g_MagicSplitWork->world[3].vy) / 4;
        g_MagicShardPos[index].vz =
            (g_MagicSplitWork->world[0].vz + g_MagicSplitWork->world[1].vz +
             g_MagicSplitWork->world[2].vz + g_MagicSplitWork->world[3].vz) / 4;
        for (j = 0; j < 4; j++) {
            g_MagicShards[index].corners[j].vx = g_MagicSplitWork->world[j].vx - g_MagicShardPos[index].vx;
            g_MagicShards[index].corners[j].vy = g_MagicSplitWork->world[j].vy - g_MagicShardPos[index].vy;
            g_MagicShards[index].corners[j].vz = g_MagicSplitWork->world[j].vz - g_MagicShardPos[index].vz;
        }
        face.g4++;
        index++;
    }
    return index;
}

// The upper faces wait longer than the lower ones.
void MagicSplitActor(void) {
    MATRIX matrix;
    BattleModel* actor = &g_BattleModels[DEAD_ACTOR];
    s32 index = 0;
    s32 delay;
    s32 i;

    for (i = 0; i < actor->numBones; i++) {
        if (actor->boneModels[i] != NULL) {
            BattleComputeRelativeMatrix(&g_BattleWorldView.m, &actor->boneTransforms[i].m, &matrix);
            SetRotMatrix(&matrix);
            SetTransMatrix(&matrix);
            index = MagicSplitModel(actor->boneModels[i], index);
        }
    }
    for (i = 0; i < DEAD_SHARDS; i++) {
        delay = rand() % 200 + 3700;
        g_MagicShardStart[i].time = (g_MagicShardPos[i].vz + delay) * 450 / 3700;
        g_MagicShardStart[i].speed = -(rand() % 5);
        g_MagicShardFade[i] = 0;
    }
}
