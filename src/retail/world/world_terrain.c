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

#define NUM_ARC_TANGENTS 512 // for the ratios from 0 to 2

enum { TERRAIN_ROPE_BRIDGE = 13, TERRAIN_BRIDGE = 14 };

extern s32 g_WorldChocoboTerrains[5]; // for each kind

s32 WmGetChocoboKind(void);

extern s32 g_WorldCameraDistances[];
extern s32 g_WorldCameraHeights[];
extern s32 g_WorldCameraTransitionDistance;
extern s32 g_WorldCameraPreviousView;
extern u16 g_WorldArcTangents[NUM_ARC_TANGENTS];
extern MATRIX g_WorldViewRotation;
extern MATRIX g_WorldViewOffset;
extern s16 g_WorldViewPitch;

s16 WmUpdateCameraTransition(void);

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
        if (WorldGetEnterState() == ENTER_LEAVES) {
            return IS_ONE_OF(ground, isOnBridge ? TERRAINS_BRIDGE : TERRAINS_CHOCOBO) && isFree;
        }
        return IS_ONE_OF(ground, isOnBridge ? TERRAINS_BRIDGE : TERRAINS_CHOCOBO);
    case 19:
        if (WorldGetEnterState() == ENTER_LEAVES) {
            return IS_ONE_OF(ground, isOnBridge ? TERRAINS_BRIDGE : TERRAINS_CHOCOBO) && isFree;
        }
        return IS_ONE_OF(ground, !isOnBridge ? g_WorldChocoboTerrains[WmGetChocoboKind()] : TERRAINS_BRIDGE);
    case 3:
        if (WorldGetEnterState() == ENTER_LEAVES) {
            return IS_ONE_OF(ground, TERRAINS_LANDING) && isFree;
        }
        if (g_WorldBoarding < 0) {
            return TERRAIN(ground) == 0;
        }
        return 1;
    case 5:
        if (WmIsPcEntityPosNeedRecalculation()) {
            if (WorldGetEnterState() == ENTER_LEAVES) {
                return IS_ONE_OF(ground, TERRAINS_SHALLOW);
            }
            if (g_WorldBoarding < 0) {
                return IS_ONE_OF(ground, TERRAINS_SHALLOW);
            }
            return 1;
        }
        if (WorldGetEnterState() == ENTER_LEAVES) {
            return IS_ONE_OF(ground, TERRAINS_BEACH);
        }
        return IS_ONE_OF(ground, TERRAINS_SHALLOW);
    case 6:
        if (WorldGetEnterState() == ENTER_LEAVES) {
            return IS_ONE_OF(ground, TERRAINS_LANDING) && isFree;
        }
        return IS_ONE_OF(ground, TERRAINS_BUGGY);
    case 13:
        if (WorldGetEnterState() == ENTER_LEAVES) {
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

s32 WmGetCameraView(void) { return g_WorldCameraView; }

s32 WmGetRealCamRot(void) { return g_WorldCameraAngle & (FULL_TURN - 1); }

void WmSetDesiredCamRot(s32 angle) { g_WorldCameraTargetAngle = angle & (FULL_TURN - 1); }

void WmSetCamRot(s32 angle) { g_WorldCameraAngle = g_WorldCameraTargetAngle = angle & (FULL_TURN - 1); }

void WorldSetControlMode(s32 mode) {
    g_WorldControlMode = mode;
    if (mode == 1) {
        g_WorldCameraTransitionDistance = g_WorldCameraDistances[g_WorldCameraView];
        g_WorldCameraTransition = g_WorldCameraHeights[g_WorldCameraView];
    }
}

s32 WorldGetControlMode(void) { return g_WorldControlMode; }

s32 WorldGetCameraRoll(void) { return g_WorldCameraRoll; }

void WorldSetCameraRoll(s32 roll) { g_WorldCameraRoll = roll; }

s32 WmGetWmId(void) { return g_WorldMapId; }

// Turns the camera to the player, who stands on the ground at the given distance
void WmCalcViewMatrix(s16 angle) {
    SVECTOR rotation;
    VECTOR offset;
    VECTOR out;
    MATRIX view;
    MATRIX roll;
    s32 value;

    rotation.vx = WmUpdateCameraTransition();
    rotation.vz = 0;
    rotation.vy = 0;
    RotMatrix(&rotation, &view);
    offset.vz = 0;
    offset.vy = 0;
    offset.vx = 0;
    TransMatrix(&view, &offset);
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    rotation.vy = 0;
    rotation.vx = 0;
    rotation.vz = g_WorldCameraDistance;
    RotTrans(&rotation, &out, &value);
    offset.vx = 0;
    offset.vy = 0;
    value = out.vy * 16 - g_WorldGroundHeight;
    offset.vz = g_WorldCameraDistance;
    TransMatrix(&g_WorldViewOffset, &offset);
    value = value * 256 / (out.vz * 16);
    if (value < 0) {
        value = 0;
    } else if (value >= NUM_ARC_TANGENTS) {
        value = NUM_ARC_TANGENTS - 1;
    }
    g_WorldViewPitch = rotation.vx = g_WorldArcTangents[value] + FULL_TURN / 2;
    rotation.vy = angle;
    rotation.vz = 0;
    RotMatrix(&rotation, &view);
    rotation.vy = 0;
    rotation.vx = 0;
    rotation.vz = g_WorldCameraRoll;
    RotMatrix(&rotation, &roll);
    MulMatrix0(&roll, &view, &g_WorldViewRotation);
}

// Moves the origin to a point given relative to the player
void WmSetTranslationVectorInScreenSpace(SVECTOR* point) {
    MATRIX matrix;
    SVECTOR ground;
    VECTOR out;
    s32 flag;

    ground = *point;
    ground.vy = -g_WorldGroundHeight;
    SetRotMatrix(&g_WorldViewRotation);
    SetTransMatrix(&g_WorldViewOffset);
    RotTrans(&ground, &out, &flag);
    TransMatrix(&matrix, &out);
    SetTransMatrix(&matrix);
}

void WmApplyViewMatrix(void) {
    SetRotMatrix(&g_WorldViewRotation);
    SetTransMatrix(&g_WorldViewOffset);
}

s16 WorldGetViewPitch(void) { return g_WorldViewPitch; }

void WmSetCamView(s32 view) {
    s32 previous;

    previous = g_WorldCameraView;
    g_WorldCameraView = view;
    g_WorldCameraPreviousView = previous;
    if ((u32)view < VIEW_BEHIND && g_WorldMapId != WORLD_MAP_SNOW) {
        g_WorldCameraTargetAngle = 0;
    }
    g_WorldScreenTargetShift = g_WorldCameraView == VIEW_HIGH ? 120 : 160;
    g_WorldCameraRotation = g_WorldCameraView != VIEW_AIRSHIP ? 120 : 0;
}
