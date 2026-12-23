//! PSYQ=3.3 CC1=2.6.3
#include "knights.h"
#include "model_prims.h"

#define SHARD_COUNT 273
#define SHARD_ROWS 25
#define OUT_OF_RANGE(x) ((u32)((x) + 0x4000) > 0x8000)

typedef struct {
    s16 startFrame;
    s16 frame;
    s16 pad04[14];
} KnightShatterEffect;

// One face of the wall that breaks.
typedef struct {
    s16 row; // the rows start one after the other
    s16 size;
    s16 shrink;
    s16 pad06;
    SVECTOR pos;
    SVECTOR vel;
    SVECTOR rot;
    SVECTOR spin;
} KnightShard;

typedef struct {
    KnightShard shards[SHARD_COUNT];
    MATRIX mats[SHARD_COUNT];
    u32 colors[SHARD_COUNT];
    u_long ot[2][0x1000];
} KnightShardBuffer;

typedef struct {
    s32 vertSize;
    u8 data[1]; // vertices, then the number of faces and the faces
} KnightShardModel;

typedef struct {
    VECTOR scale;
    MATRIX mat;
} KnightShardWork;

typedef struct {
    SVECTOR rot;
    VECTOR scale;
    MATRIX mat;
} KnightShatterWork;

extern KnightShatterEffect g_BattleEffectSlots[];
extern KnightShardModel g_MagicShardModel;
extern KnightShardBuffer g_MagicShardBuffer;
extern KnightShard* g_MagicShards;
extern MATRIX* g_MagicShardMats;
extern u32* g_MagicShardColors;
extern u_long (*g_MagicShardOt)[0x1000];
extern KnightShardWork* g_MagicShardWaveWork;
extern KnightShardWork* g_MagicShardFlyWork;
extern ModelRenderDesc g_MagicShardRender;
extern s32 g_MagicShardPage;
extern TILE g_MagicShardTiles[2];
extern KnightShatterWork* g_MagicShatterWork;

void* MagicAddUnitPrims(s32 actor, u_long* ot, s32 shift, void* prim);
void* MagicAddShards(ModelRenderDesc* desc, u_long* ot, s32 shift, void* prim, MATRIX* mats, u32* colors);

void MagicInitShards(void) {
    VECTOR edgeA;
    VECTOR edgeB;
    VECTOR normal;
    u8* data;
    s16* face; // starts with the offsets of the three corners
    KnightShard* shard;
    SVECTOR* a;
    SVECTOR* b;
    SVECTOR* c;
    s32 count;
    s32 i;
    s32 speed;

    g_MagicShards = g_MagicShardBuffer.shards;
    g_MagicShardMats = g_MagicShardBuffer.mats;
    g_MagicShardColors = g_MagicShardBuffer.colors;
    g_MagicShardOt = g_MagicShardBuffer.ot;
    data = g_MagicShardModel.data;
    face = (s16*)(data + g_MagicShardModel.vertSize);
    count = *face;
    face += 2;
    shard = g_MagicShards;
    for (i = 0; i < count; i++) {
        a = MODEL_VERTEX(data, face[0]);
        b = MODEL_VERTEX(data, face[1]);
        c = MODEL_VERTEX(data, face[2]);
        shard->pos.vx = (a->vx + b->vx + c->vx) / 3;
        shard->pos.vy = (a->vy + b->vy + c->vy) / 3;
        shard->pos.vz = (a->vz + b->vz + c->vz) / 3;
        edgeA.vx = a->vx - b->vx;
        edgeA.vy = a->vy - b->vy;
        edgeA.vz = a->vz - b->vz;
        edgeB.vx = b->vx - c->vx;
        edgeB.vy = b->vy - c->vy;
        edgeB.vz = b->vz - c->vz;
        OuterProduct0(&edgeA, &edgeB, &normal);
        while (OUT_OF_RANGE(normal.vx) || OUT_OF_RANGE(normal.vy) || OUT_OF_RANGE(normal.vz)) {
            normal.vx >>= 1;
            normal.vy >>= 1;
            normal.vz >>= 1;
        }
        VectorNormal(&normal, &normal);
        speed = rand() % 500 + 1000;
        shard->vel.vx = (speed * normal.vx) >> 12;
        shard->vel.vy = (speed * normal.vy) >> 12;
        shard->vel.vz = (speed * normal.vz) >> 12;
        shard->row = SHARD_ROWS - (shard->pos.vy + 12300) / 984;
        shard->rot.vx = 0;
        shard->rot.vy = 0;
        shard->rot.vz = 0;
        shard->spin.vx = rand() % 16 - 8;
        shard->spin.vy = rand() % 16 - 8;
        shard->spin.vz = rand() % 16 - 8;
        shard->size = 0x1000;
        shard->shrink = rand() % 20 + 4;
        shard++;
        face += 8;
        g_MagicShardColors[i] = 0x22FFFFFF;
    }
}

// The rows of the wall tilt one after the other.
void MagicShakeShards(MATRIX* view, s32 frame) {
    KnightShard* shard = g_MagicShards;
    MATRIX* mat = g_MagicShardMats;
    s32 i;

    for (i = 0; i < SHARD_COUNT; shard++, mat++, i++) {

        if (!g_BattlePaused) {
            if (shard->row >= frame && shard->row < frame + 5) {
                shard->rot.vx += shard->spin.vx;
                shard->rot.vy += shard->spin.vy;
                shard->rot.vz += shard->spin.vz;
                shard->size -= shard->shrink;
            }
        }
        RotMatrix(&shard->rot, &g_MagicShardWaveWork->mat);
        g_MagicShardWaveWork->mat.t[0] = shard->pos.vx;
        g_MagicShardWaveWork->mat.t[1] = shard->pos.vy;
        g_MagicShardWaveWork->mat.t[2] = shard->pos.vz;
        g_MagicShardWaveWork->scale.vx = g_MagicShardWaveWork->scale.vy = 0x1000;
        g_MagicShardWaveWork->scale.vz = shard->size;
        ScaleMatrix(&g_MagicShardWaveWork->mat, &g_MagicShardWaveWork->scale);
        CompMatrix(view, &g_MagicShardWaveWork->mat, mat);
    }
}

void MagicFlyShards(MATRIX* view, s32 frame, s32 scale) {
    KnightShard* shard = g_MagicShards;
    MATRIX* mat = g_MagicShardMats;
    s32 i;
    s32 age;
    u32 color;
    u32 code;

    for (i = 0; i < SHARD_COUNT; shard++, mat++, i++) {
        if (!g_BattlePaused) {
            if (SHARD_ROWS - shard->row < frame) {
                shard->pos.vx += shard->vel.vx;
                shard->pos.vy += shard->vel.vy;
                shard->pos.vz += shard->vel.vz;
                shard->vel.vx = (shard->vel.vx * 15) >> 4;
                shard->vel.vy = ((shard->vel.vy * 15) >> 4) - 10;
                shard->vel.vz = (shard->vel.vz * 15) >> 4;
                shard->rot.vx += shard->spin.vx;
                shard->rot.vy += shard->spin.vy;
                shard->rot.vz += shard->spin.vz;
                age = frame - (SHARD_ROWS - shard->row);
                if (age < 30) {
                    color = 0xFF - (age << 8) / 30;
                    code = (color << 8) | 0x22000000;
                    color = color | code | (color << 16);
                } else {
                    color = 0x22000000;
                }
                g_MagicShardColors[i] = color;
            }
        }
        RotMatrix(&shard->rot, &g_MagicShardFlyWork->mat);
        g_MagicShardFlyWork->mat.t[0] = shard->pos.vx;
        g_MagicShardFlyWork->mat.t[1] = shard->pos.vy;
        g_MagicShardFlyWork->mat.t[2] = shard->pos.vz;
        g_MagicShardFlyWork->scale.vx = (shard->size * scale) >> 12;
        g_MagicShardFlyWork->scale.vy = scale;
        g_MagicShardFlyWork->scale.vz = scale;
        ScaleMatrix(&g_MagicShardFlyWork->mat, &g_MagicShardFlyWork->scale);
        CompMatrix(view, &g_MagicShardFlyWork->mat, mat);
    }
}

// The dark space of the knights breaks and the units behind it can be seen. It has its own ordering tables.
void MagicDrawShatter(void) {
    KnightShatterEffect* effect = CURRENT_EFFECT;
    s32 i;
    s32 frame;
    s32 t;

    if (effect->frame == 0) {
        MagicInitShards();
    }
    ClearOTagR(g_MagicShardOt[g_MagicShardPage], 0x1000);
    for (i = 0; i < NUM_BATTLE_ACTOR; i++) {
        if ((g_MagicHiddenUnits >> i) & 1) {
            if ((g_BattleModels[i].specialFlags & BATTLE_MODEL_LOADED) &&
                !(g_MagicSavedFlags[i] & (BATTLE_MODEL_INACTIVE | BATTLE_MODEL_HIDDEN | BATTLE_MODEL_REMOVED))) {
                g_BattlePrim = MagicAddUnitPrims(i, g_MagicShardOt[g_MagicShardPage], 12, g_BattlePrim);
            }
        }
    }
    g_MagicShatterWork->rot.vx = 0;
    g_MagicShatterWork->rot.vy = 0x400;
    g_MagicShatterWork->rot.vz = 0;
    RotMatrixYXZ(&g_MagicShatterWork->rot, &g_MagicShatterWork->mat);
    g_MagicShatterWork->mat.t[0] = g_MagicShatterWork->mat.t[2] = 0;
    g_MagicShatterWork->mat.t[1] = -2000;
    CompMatrix(&g_MagicView, &g_MagicShatterWork->mat, &g_MagicShatterWork->mat);
    frame = effect->frame;
    if (frame < 30) {
        MagicShakeShards(&g_MagicShatterWork->mat, frame);
        *(u32*)&g_MagicShardTiles[g_MagicShardPage].r0 = 0x62808080;
    } else if ((frame -= 30) < 45) {
        if (frame == 0) {
            for (i = 0; i < SHARD_COUNT; i++) {
                g_MagicShards[i].spin.vx = rand() % 512 - 256;
                g_MagicShards[i].spin.vy = rand() % 512 - 256;
                g_MagicShards[i].spin.vz = rand() % 512 - 256;
            }
        }
        t = (frame << 12) / 45;
        MagicFlyShards(&g_MagicShatterWork->mat, frame, 0x1000);
        g_MagicShardTiles[g_MagicShardPage].r0 = g_MagicShardTiles[g_MagicShardPage].g0 =
            g_MagicShardTiles[g_MagicShardPage].b0 = ((0x1000 - t) * 0x80) >> 12;
        if (frame == 44) {
            effect->startFrame = EFFECT_DONE;
        }
    }
    BattleAddDrawModePrim(&g_MagicShardOt[g_MagicShardPage][0xFFE], BLEND_ADD);
    g_BattlePrim = MagicAddShards(&g_MagicShardRender, &g_MagicShardOt[g_MagicShardPage][0xFFE], 0, g_BattlePrim,
                                      g_MagicShardMats, g_MagicShardColors);
    BattleAddDrawModePrim(&g_MagicShardOt[g_MagicShardPage][0xFFE], BLEND_SUBTRACT);
    AddPrim(&g_MagicShardOt[g_MagicShardPage][0xFFE], &g_MagicShardTiles[g_MagicShardPage]);
    AddPrims(&g_cDb->ot[1], &g_MagicShardOt[g_MagicShardPage][0xFFF], g_MagicShardOt[g_MagicShardPage]);
    g_MagicShardPage ^= 1;
    if (!g_BattlePaused) {
        effect->frame++;
    }
}
