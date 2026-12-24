//! PSYQ=3.3 CC1=2.6.3
// Random numbers, distances and directions.
#include "world_private.h"
#include <psxsdk/inline_o.h>

#define NUM_RANDOM 521
#define RANDOM_LAG 32

extern s32 g_WorldRandomIndex;
extern u8 g_WorldRandom[NUM_RANDOM];
extern u16 g_WorldArcTangents[];

void WmRandomTwiddle(void) {
    s32 i;

    for (i = 0; i < RANDOM_LAG; i++) {
        g_WorldRandom[i] ^= g_WorldRandom[NUM_RANDOM - RANDOM_LAG + i];
    }
    for (i = RANDOM_LAG; i < NUM_RANDOM; i++) {
        g_WorldRandom[i] ^= g_WorldRandom[i - RANDOM_LAG];
    }
}

void WmRandomInit(s32 seed) {
    s32 bit;
    s32 i;
    u32 value;
    u32 values[NUM_RANDOM];

    value = 0;
    for (i = 0; i < 17; i++) {
        for (bit = 31; bit >= 0; bit--) {
            seed = (seed * 1566083941) + 1;
            value = (value >> 1) | (seed & 0x80000000);
        }
        values[i] = value;
    }
    values[16] = (values[16] << 23) ^ (values[0] >> 9) ^ values[0xF];
    for (i = 17; i < NUM_RANDOM; i++) {
        values[i] = (values[i - 17] << 23) ^ (values[i - 16] >> 9) ^ values[i - 1];
    }
    for (i = 0; i < NUM_RANDOM; i++) {
        g_WorldRandom[i] = values[i];
    }
    WmRandomTwiddle();
    WmRandomTwiddle();
    WmRandomTwiddle();
    g_WorldRandomIndex = NUM_RANDOM - 1;
}

s32 WmRandom(void) {
    g_WorldRandomIndex++;
    if (g_WorldRandomIndex > NUM_RANDOM - 1) {
        WmRandomTwiddle();
        g_WorldRandomIndex = 0;
    }
    return g_WorldRandom[g_WorldRandomIndex];
}

// The world has no edges, so the distance is the shorter way around
s32 WmGetDistanceBetweenPoints(VECTOR* a, VECTOR* b) {
    s32 dx;
    s32 dy;
    s32 dz;

    dx = DISTANCE(a->vx, b->vx);
    if (dx >= WORLD_WIDTH / 2) {
        dx = WORLD_WIDTH - dx;
    }
    dy = DISTANCE(a->vy, b->vy);
    dz = DISTANCE(a->vz, b->vz);
    if (dz >= WORLD_HEIGHT / 2) {
        dz = WORLD_HEIGHT - dz;
    }
    return dx + dy + dz;
}

void WmRotateVectorByYAngle(SVECTOR* vector, s16 angle) {
    MATRIX m;
    SVECTOR rotation;
    VECTOR moved;

    if (vector != NULL) {
        moved.vx = moved.vy = moved.vz = 0;
        rotation.vx = rotation.vz = 0;
        rotation.vy = angle;
        RotMatrix(&rotation, &m);
        SetRotMatrix(&m);
        TransMatrix(&m, &moved);
        SetTransMatrix(&m);
        gte_ldv0(vector);
        gte_rt();
        gte_stlvnl(&moved);
        vector->vx = moved.vx;
        vector->vy = moved.vy;
        vector->vz = moved.vz;
    }
}

s16 WmGetRotFromVector(s32 x, s32 z) {
    s32 angle;
    s32 left;
    s32 back;

    angle = 0;
    if (x != 0 || z != 0) {
        if (z >= 0) {
            if (x >= 0) {
                if (x >= z) {
                    angle = FULL_TURN / 4 - g_WorldArcTangents[(z << 8) / x];
                } else {
                    angle = g_WorldArcTangents[(x << 8) / z];
                }
            } else {
                left = -x;
                if (z >= left) {
                    angle = -g_WorldArcTangents[(left << 8) / z];
                } else {
                    angle = g_WorldArcTangents[(z << 8) / left] - FULL_TURN / 4;
                }
            }
        } else if (x < 0) {
            left = -x;
            back = -z;
            if (left >= back) {
                angle = -g_WorldArcTangents[(back << 8) / left] - FULL_TURN / 4;
            } else {
                angle = g_WorldArcTangents[(left << 8) / back] - HALF_TURN;
            }
        } else {
            back = -z;
            if (back >= x) {
                angle = HALF_TURN - g_WorldArcTangents[(x << 8) / back];
            } else {
                angle = g_WorldArcTangents[(back << 8) / x] + FULL_TURN / 4;
            }
        }
    }
    return angle;
}

s16 WmGetRotFromEntityToEntity(VECTOR* from, VECTOR* to) {
    return WmGetRotFromVector(to->vx - from->vx, to->vz - from->vz);
}
