//! PSYQ=3.3 CC1=2.6.3
#include "world_chunk.h"

#define TERRAIN(ground) ((ground) & 0x1F)
#define SCRIPT(ground) ((ground) & 0xE0) // SCRIPT_BLOCKED: only vehicles that fly get there
#define SCRIPT_BLOCKED 0xE0
#define IS_ONE_OF(ground, terrains) (((terrains) >> TERRAIN(ground)) & 1)

#define TERRAINS_BRIDGE 0x20006000
#define TERRAINS_ON_FOOT 0x721B6F83
#define TERRAINS_CHOCOBO 0x321B6F83
#define TERRAINS_LANDING 0x021B6F83
#define TERRAINS_SHALLOW 0x70
#define TERRAINS_BEACH 0x20800
#define TERRAINS_BUGGY 0x331B6F13
#define TERRAINS_SUBMARINE 0x4048008
#define TERRAINS_CARGO_SHIP 0x4040008

enum { TERRAIN_ROPE_BRIDGE = 13, TERRAIN_BRIDGE = 14 };

extern s32 g_WorldChocoboTerrains[5]; // for each kind
extern s32 g_WorldBoarding;           // below 0: somebody gets off

s32 WmGetChocoboKind(void);
s32 WorldGetControlMode(void);
s32 WmIsPcEntityPosNeedRecalculation(void);

// Can a model stand on this kind of ground?
s32 WmIsTerrainPassableByModel(s32 ground, u8 model) {
    s32 isFree;
    s32 isOnBridge;

    isFree = SCRIPT(ground) != SCRIPT_BLOCKED;
    isOnBridge = 0;
    if ((WmGetPcEntityTerrainId() == TERRAIN_ROPE_BRIDGE || WmGetPcEntityTerrainId() == TERRAIN_BRIDGE) &&
        WmGetModelIdFromPcEntity() == model) {
        isOnBridge = 1;
    }
    switch (model) {
    case 0:
    case 1:
    case 2:
        return IS_ONE_OF(ground, isOnBridge ? TERRAINS_BRIDGE : TERRAINS_ON_FOOT);
    case 4:
        if (WorldGetControlMode() == 2) {
            return IS_ONE_OF(ground, isOnBridge ? TERRAINS_BRIDGE : TERRAINS_CHOCOBO) && isFree;
        }
        return IS_ONE_OF(ground, isOnBridge ? TERRAINS_BRIDGE : TERRAINS_CHOCOBO);
    case 19:
        if (WorldGetControlMode() == 2) {
            return IS_ONE_OF(ground, isOnBridge ? TERRAINS_BRIDGE : TERRAINS_CHOCOBO) && isFree;
        }
        return IS_ONE_OF(ground, !isOnBridge ? g_WorldChocoboTerrains[WmGetChocoboKind()] : TERRAINS_BRIDGE);
    case 3:
        if (WorldGetControlMode() == 2) {
            return IS_ONE_OF(ground, TERRAINS_LANDING) && isFree;
        }
        if (g_WorldBoarding < 0) {
            return TERRAIN(ground) == 0;
        }
        return 1;
    case 5:
        if (WmIsPcEntityPosNeedRecalculation()) {
            if (WorldGetControlMode() == 2) {
                return IS_ONE_OF(ground, TERRAINS_SHALLOW);
            }
            if (g_WorldBoarding < 0) {
                return IS_ONE_OF(ground, TERRAINS_SHALLOW);
            }
            return 1;
        }
        if (WorldGetControlMode() == 2) {
            return IS_ONE_OF(ground, TERRAINS_BEACH);
        }
        return IS_ONE_OF(ground, TERRAINS_SHALLOW);
    case 6:
        if (WorldGetControlMode() == 2) {
            return IS_ONE_OF(ground, TERRAINS_LANDING) && isFree;
        }
        return IS_ONE_OF(ground, TERRAINS_BUGGY);
    case 13:
        if (WorldGetControlMode() == 2) {
            return IS_ONE_OF(ground, TERRAINS_LANDING) && isFree;
        }
        return IS_ONE_OF(ground, TERRAINS_SUBMARINE);
    case 8:
        return IS_ONE_OF(ground, TERRAINS_CARGO_SHIP);
    case 100:
        return TERRAIN(ground) == 7;
    }
    return 1;
}

#define POSITION ((SVECTOR*)0x1F8003F8)
#define GROUND(triangle) ((triangle)->ground | ((triangle)->flags << 8))
#define SAME_CHUNK(stored, chunk) (*(s32*)&(stored)->x == *(s32*)&(chunk)->x) // x and z at once

s32 WorldTriangleContains(WorldTriangle* triangle, SVECTOR* position, s32* height);

// Finds the triangle under a model, first among the last ones it stood on. Of a few it takes the nearest in height
s32 WorldFindTriangle(WorldChunk* chunk, SVECTOR* position, WorldStoredTriangle* last, s16* height,
                      WorldTriangle** outTriangle, s16* outGround, u8 model) {
    s32 triangleHeight;
    SVECTOR* v;
    WorldStoredTriangle* stored;
    WorldTriangle* triangle;
    WorldTriangle* found;
    s32 result;
    s32 nearest;
    s32 foundHeight;
    s32 distance;
    s32 previousHeight;
    s32 ground;
    s32 foundGround;

    v = POSITION;
    result = 0;
    *v = *position;
    nearest = 0x7FFFFFFF;
    previousHeight = *height;
    found = NULL;
    if (last) {
        for (stored = last; stored < &last[NUM_STORED_TRIANGLES] && result <= 0; stored++) {
            if (stored->tri && SAME_CHUNK(stored, chunk) && WorldTriangleContains(stored->tri, v, &triangleHeight)) {
                result = -1;
                foundHeight = triangleHeight;
                foundGround = GROUND(stored->tri);
                if (WmIsTerrainPassableByModel(foundGround, model)) {
                    found = stored->tri;
                    result = 1;
                }
            }
        }
    }
    if (result == 0) {
        for (triangle = chunk->triangles; triangle < &chunk->triangles[chunk->numTriangles]; triangle++) {
            if (WorldTriangleContains(triangle, v, &triangleHeight)) {
                ground = GROUND(triangle);
                if (model != 3 && model != 5 && g_WorldMapId != WORLD_MAP_UNDERWATER) {
                    distance = triangleHeight - previousHeight > 0 ? triangleHeight - previousHeight
                                                                   : previousHeight - triangleHeight;
                } else {
                    distance = triangleHeight;
                }
                if (distance < nearest) {
                    result++;
                    found = triangle;
                    foundGround = ground;
                    nearest = distance;
                    foundHeight = triangleHeight;
                }
            }
        }
        if (result) {
            if (last && found) {
                for (stored = &last[NUM_STORED_TRIANGLES - 2]; stored >= last; stored--) {
                    stored[1] = stored[0];
                }
                last->tri = found;
                last->x = chunk->x;
                last->z = chunk->z;
            }
            if (!WmIsTerrainPassableByModel(foundGround, model)) {
                found = NULL;
                result = 0;
            }
        }
    }
    if (outGround) {
        *outGround = foundGround;
    }
    if (height) {
        *height = foundHeight;
    }
    if (outTriangle) {
        *outTriangle = found;
    }
    return result > 0;
}
