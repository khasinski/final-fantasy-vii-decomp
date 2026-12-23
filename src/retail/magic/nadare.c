//! PSYQ=3.3 CC1=2.6.3
#include "nadare.h"

extern s32 g_MagicIceSize;            // of the vertex pool
extern SVECTOR g_MagicIceVertices[]; // the pool, the count of shards and the shards
extern s16 g_MagicShardOrder[SHARD_COUNT];
extern s16 g_MagicShardFalls[SHARD_COUNT];
extern SVECTOR g_MagicShardOffsets[SHARD_COUNT];
extern s16 g_MagicNextShard;
extern SpriteRenderDesc g_MagicIceMist;
extern s32 g_MagicIceMistFrames;
extern SVECTOR g_MagicIceAngles;
extern VECTOR g_MagicIceScale;
extern ModelRenderDesc g_MagicIce;
extern SpriteRenderDesc g_MagicSnow;
extern s32 g_MagicSnowFrames;

// Sorts the shards by height, the lowest first: they fall in this order. Declared with a result
// that is never set; as a void function it does not match.
s32 MagicSortShards(void) {
    MagicShardFace* faces;
    SVECTOR* vertex;
    u8* vertices;
    s16 lowest;
    s16 shard;
    s16 y;
    s16 i;
    s16 j;

    for (i = 0; i < SHARD_COUNT; i++) {
        g_MagicShardFalls[i] = 0;
        g_MagicShardOffsets[i].vx = g_MagicShardOffsets[i].vy = g_MagicShardOffsets[i].vz = 0;
    }
    for (i = 0; i < SHARD_COUNT; i++) {
        vertices = (u8*)g_MagicIceVertices;
        faces = (MagicShardFace*)(vertices + g_MagicIceSize);
        faces = (MagicShardFace*)((s32*)faces + 1);
        lowest = -0x8000;
        for (j = 0; j < SHARD_COUNT; j++) {
            if (g_MagicShardFalls[j] == 0) {
                vertex = (SVECTOR*)(vertices + faces[j].v0);
                y = vertex->vy;
                if (y > lowest) {
                    lowest = y;
                    shard = j;
                }
            }
        }
        g_MagicShardOrder[i] = shard;
        g_MagicShardFalls[shard] = 1;
    }
    for (i = 0; i < SHARD_COUNT; i++) {
        g_MagicShardFalls[i] = 0;
    }
}

void MagicDropShards(void) {
    MagicAvalancheEffect* effect = CURRENT_EFFECT;
    MagicShardFace* faces;
    s32 shard;
    s16 i;

    if (!g_BattlePaused) {
        if (effect->frame == FALL_FRAME) {
            BattlePlaySoundAtActor(0x18A, -1, 0x40);
        }
        if (effect->frame >= FALL_FRAME) {
            if (g_MagicNextShard != SHARD_COUNT) {
                for (i = 0; i < 2; i++) {
                    shard = g_MagicShardOrder[g_MagicNextShard];
                    g_MagicNextShard++;
                    g_MagicShardFalls[shard] = 1;
                }
            }
            faces = (MagicShardFace*)((s32*)g_MagicIceVertices + 1);
            faces = (MagicShardFace*)((u8*)faces + g_MagicIceSize);
            for (i = 0; i < SHARD_COUNT; i++) {
                if (g_MagicShardFalls[i] == 1) {
                    g_MagicShardOffsets[i].vy += 40;
                    if (faces[i].grey != 0) {
                        faces[i].grey -= 0x10;
                    }
                }
            }
        }
        effect->frame++;
        if (effect->frame == ICE_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawIceMist(void) {
    MagicAvalancheEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x2000, 0);
    g_MagicIceMist.frameIndex = effect->frame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicIceMist, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vy += 80;
        effect->frame++;
        if (effect->frame >= g_MagicIceMistFrames) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

// The ice around a target, which falls apart from below.
void MagicDrawIce(void) {
    MATRIX view;
    MATRIX spin;
    MagicAvalancheEffect* effect = CURRENT_EFFECT;
    MagicAvalancheEffect* mist;
    s16 frame;
    s16 angle;

    RotMatrixYXZ(&g_MagicIceAngles, &view);
    ScaleMatrix(&view, &g_MagicIceScale);
    view.t[0] = effect->pos.vx;
    view.t[1] = effect->pos.vy;
    view.t[2] = effect->pos.vz;
    CompMatrix(&g_BattleWorldView.m, &view, &view);
    RotMatrixYXZ(&g_MagicIceAngles, &spin);
    SetFarColor(0, 0, 0);
    g_MagicPrimBuffer = MagicAddScatteredPrims(
        &g_MagicIce, (ScatterBucket*)g_cDb->ot, 12, g_MagicPrimBuffer, g_MagicShardOffsets, &view, &spin);
    if (!g_BattlePaused) {
        if (effect->frame >= FALL_FRAME && effect->frame < 48) {
            frame = effect->frame - FALL_FRAME;
            mist = &g_BattleEffectSlots[BattleEffectRegister(MagicDrawIceMist)];
            angle = rand() % 0x1000;
            mist->pos.vx = effect->pos.vx + (rsin(angle) * 700 >> 12);
            mist->pos.vz = effect->pos.vz + (rcos(angle) * 700 >> 12);
            mist->pos.vy = -frame * 90 + rand() % 400 - 200;
        }
        effect->frame++;
        if (effect->frame == ICE_FRAMES) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}

void MagicDrawSnow(void) {
    MagicAvalancheEffect* effect = CURRENT_EFFECT;

    BattleSetBillboardMatrix(&effect->pos, 0x3000, 0);
    g_MagicSnow.frameIndex = effect->frame;
    g_MagicPrimBuffer = BattleSpriteAnimAdd(&g_MagicSnow, g_cDb->ot, 12, g_MagicPrimBuffer);
    if (!g_BattlePaused) {
        effect->pos.vy -= 100;
        effect->pos.vz += g_MagicSide * 900;
        effect->frame++;
        if (effect->frame >= g_MagicSnowFrames) {
            effect->startFrame = EFFECT_DONE;
        }
    }
}
