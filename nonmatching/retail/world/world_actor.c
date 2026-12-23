//! PSYQ=3.3 CC1=2.6.3
// WorldActorsCollide is complete; the first actor and the distance use each other's registers (636 bytes).
#include "../../../src/retail/world/world_private.h"

#define ABS(x) ((x) < 0 ? -(x) : (x))
#define NUM_COLLIDING_MODELS 26
#define WORLD_WIDTH 0x48000
#define WORLD_DEPTH 0x38000
#define WRAP_DISTANCE(distance, size)                                                                                  \
    if ((distance) > (size) / 2) {                                                                                     \
        (distance) -= (size);                                                                                          \
    } else if ((distance) < -(size) / 2) {                                                                             \
        (distance) += (size);                                                                                          \
    }

extern u8 g_WorldModelShapes[NUM_COLLIDING_MODELS][8]; // a bit for each part of the ground a model stands on

// 0: apart, 1: they touch, 2: and the first comes closer
s32 WorldActorsCollide(WorldActor* actor, WorldActor* other) {
    s32 result;
    s32 dx;
    s32 dz;
    s32 distance;
    s32 distanceZ;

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
                distance += distanceZ;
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
                        if (distance >= ABS(dx) + ABS(dz)) {
                            result = 2;
                        }
                    }
                }
            }
        }
    }
    return result;
}
