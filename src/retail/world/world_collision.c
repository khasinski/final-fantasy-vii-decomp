//! PSYQ=3.3 CC1=2.6.3
#include "world_chunk.h"

#define NUM_COLLIDING_MODELS 26
#define WORLD_DEPTH 0x38000
#define WRAP_DISTANCE(distance, size)                                                                                  \
    if ((distance) > (size) / 2) {                                                                                     \
        (distance) -= (size);                                                                                          \
    } else if ((distance) < -(size) / 2) {                                                                             \
        (distance) += (size);                                                                                          \
    }

s32 WmGetModelYOffset(s32 walkmesh, s32 model);
void UpdateZolomGroundHeight(WorldChunk* chunk);
void WorldTrackEnterChunk(WorldChunk* chunk);

extern u8 g_WorldModelShapes[NUM_COLLIDING_MODELS][8]; // a bit for each part of the ground a model stands on

// 0: apart, 1: they touch, 2: and the first comes closer
s32 WorldActorsCollide(WorldActor* actor, WorldActor* other) {
    s32 result;
    s32 dx;
    s32 dz;
    s32 distance;
    s32 distanceZ;
    s32 total;

    result = 0;
    if (actor && other && actor != other && !(actor->flags & ACTOR_DISABLED) && !(other->flags & ACTOR_DISABLED) &&
        actor->model < NUM_COLLIDING_MODELS && other->model < NUM_COLLIDING_MODELS && other->model != 21 &&
        other->model != 22 && other->model != 23) {
        dx = other->pos.vx - actor->pos.vx;
        WRAP_DISTANCE(dx, WORLD_WIDTH);
        dz = other->pos.vz - actor->pos.vz;
        WRAP_DISTANCE(dz, WORLD_DEPTH);
        distance = ABS(dx);
        if (distance < 0x400) {
            distanceZ = ABS(dz);
            if (distanceZ < 0x400) {
                total = distance + distanceZ;
                dx = (dx + 0x400) >> 8;
                dz = (dz + 0x400) >> 8;
                if (dx < 8U && dz < 8U) {
                    result = ((g_WorldModelShapes[actor->model][dz] >> dx) & 1) ||
                             ((g_WorldModelShapes[other->model][7 - dz] >> (7 - dx)) & 1);
                    if (result) {
                        dx = other->pos.vx - actor->previous.vx;
                        WRAP_DISTANCE(dx, WORLD_WIDTH);
                        dz = other->pos.vz - actor->previous.vz;
                        WRAP_DISTANCE(dz, WORLD_DEPTH);
                        if (total >= ABS(dx) + ABS(dz)) {
                            result = 2;
                        }
                    }
                }
            }
        }
    }
    return result;
}

WorldActor* FindCollidingActor(WorldActor* actor) {
    WorldActor* other;
    s32 result;

    result = 0;
    other = NULL;
    if (g_WorldActiveActor != NULL) {
        if (g_WorldActiveActor->model != MODEL_SUBMARINE || WmGetWmId() != WORLD_MAP_OVERWORLD) {
            other = g_WorldActors;
            while (other != NULL) {
                result = WorldActorsCollide(g_WorldActiveActor, other);
                if (result != 0) {
                    break;
                }
                other = other->next;
            }
            if (other != NULL) {
                g_WorldActiveActor->collide = other;
            }
        }
    }
    return result < 2 ? other : NULL;
}

WorldActor* WorldActorCollide(void) {
    WorldActor* actor;

    actor = FindCollidingActor(g_WorldActiveActor);
    if (actor) {
        WorldActorStepBack();
    }
    return actor;
}

WorldActor* WmGetActiveEntityCollidingActor(void) {
    return g_WorldActiveActor != NULL ? g_WorldActiveActor->collide : NULL;
}

void WorldPlayerShow(void) {
    if (g_WorldPlayer != NULL) {
        g_WorldPlayer->flags |= ACTOR_VISIBLE;
    }
}

void WorldActorsUpdateInChunk(WorldChunk* chunk) {
    SVECTOR inChunk;
    s16 chunkX;
    s16 chunkZ;
    WorldActor* actor;

    for (actor = g_WorldActors; actor != NULL; actor = actor->next) {
        if (actor != g_WorldPlayer) {
            WmExtractLoopCoordsTopBottomParts(&actor->pos, &inChunk, &chunkX, &chunkZ);
            if ((chunkX == chunk->x) && (chunkZ == chunk->z)) {
                WorldFindTriangle(chunk, &inChunk, actor->triangles, &actor->ground, 0, &actor->walkmesh, actor->model);
                if (!(actor->flags & ACTOR_DISABLED)) {
                    actor->pos.vy = actor->ground + WmGetModelYOffset(actor->walkmesh, actor->model);
                }
                actor->flags |= ACTOR_VISIBLE;
            }
        }
    }

    UpdateZolomGroundHeight(chunk);
    WorldTrackEnterChunk(chunk);
}
