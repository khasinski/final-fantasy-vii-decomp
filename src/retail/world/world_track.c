//! PSYQ=3.3 CC1=2.6.3
#include "world_private.h"

#define CHUNK_SHIFT 13

typedef struct WorldTriangle {
    u8 vertices[3];
    u8 ground; // terrain in the low 5 bits, script above
    u8 uvs[6];
    u8 texture;
    u8 flags;
} WorldTriangle; // size: 0xC

typedef struct WorldChunk {
    /* 0x00 */ struct WorldChunk* next;
    /* 0x04 */ WorldTriangle* triangles;
    /* 0x08 */ SVECTOR* vertices;
    /* 0x0C */ SVECTOR* normals;
    /* 0x10 */ s16 x;
    /* 0x12 */ s16 z;
    /* 0x14 */ s16 numTriangles;
    /* 0x16 */ s16 numVertices;
} WorldChunk; // size: 0x18

typedef struct {
    WorldChunk* chunk;
    WorldTriangle* triangle;
    u8 tried;      // edges, a bit for each
} WorldTrackPoint; // size: 0xC

#define TRACK_SIZE 40
#define CRATER_X 0x3A681
#define CRATER_Z 0x2195F
#define WALK_SPEED 120
#define TRACK_TERRAINS 0x321B6F83 // a bit for each terrain the track can cross
#define CHUNK_LOW 10              // vertices on the border of a chunk
#define CHUNK_HIGH 0x1FF7
#define WORLD_COLUMNS 36
#define WORLD_ROWS 28
#define CAN_CROSS(triangle)                                                                                            \
    (!((triangle)->flags & TRIANGLE_ON_TRACK) && ((triangle)->ground & 0xE0) != 0xE0 &&                                \
     ((TRACK_TERRAINS >> ((triangle)->ground & 0x1F)) & 1))

enum { TRIANGLE_ON_TRACK = 0x40 };
enum { EDGE_01 = 1, EDGE_12 = 2, EDGE_20 = 4, EDGE_ALL = 7 };
enum { TRACK_READY = 2, TRACK_FAILED = 3 };
enum { BORDER_NONE, BORDER_LEFT, BORDER_TOP, BORDER_RIGHT, BORDER_BOTTOM };
enum { MOVE_NEXT = 1, MOVE_FORWARD = 2, MOVE_PLACE = 4, MOVE_WALK = 8 };
enum { TRACK_EXTENDED, TRACK_BLOCKED, TRACK_NEXT_CHUNK, TRACK_COMPLETE, TRACK_IMPOSSIBLE };

extern WorldTrackPoint g_WorldTrack[];
extern WorldTrackPoint* g_WorldTrackCurrent;
extern WorldTrackPoint* g_WorldTrackEnd;
extern s32 g_WorldTrackState;
extern s32 g_WorldTrackAroundCrater;
extern WorldTrackPoint* g_WorldTrackPositions[3];
extern s32 g_WorldTrackMoves[3];
extern VECTOR g_WorldTrackTargets[3];
extern s32 g_WorldTrackDirections[3];
extern s32 g_WorldTrackDistances[3];
extern s32 g_WorldTrackEvent;
extern s32 g_WorldTrackBorder; // the track waits for a chunk behind this border
extern s16 g_WorldTrackNextX;
extern s16 g_WorldTrackNextZ;
extern SVECTOR g_WorldTrackNextPosition;
extern WorldTriangle* g_WorldTrackLastTriangle;

s32 WmGetModelIdFromActiveEntity(void);
s32 WmGetRotFromEntityToEntity(VECTOR* from, VECTOR* to);
void WmSetActiveEntityDirectionAndRot(s16 direction);
void WmRotateVectorByYAngle(SVECTOR* vector, s16 angle);
void WmMoveActiveEntity(s16 x, s16 z);
void WorldTrackArrive(s32 index);
void WmSetControls(s32 enabled);
void WmFadeOut(s32 type, s32 speed);
void WmSetActiveEntityPos(VECTOR* position);
s32 WmGetTriangleEdgeFacingCamera(WorldTrackPoint* point);
void WmDebugError(s32 code);
void RegisterChunk(WorldChunk* chunk);
s32 WorldFindTriangle(WorldChunk* chunk, SVECTOR* position, WorldStoredTriangle* last, s16* height,
                      WorldTriangle** triangle, s16* ground, u8 model);
void GetTriangleCenter(WorldTrackPoint* point, VECTOR* center);

#define DISTANCE(a, b) ((a) - (b) > 0 ? (a) - (b) : (b) - (a))
// Distance between a position and the middle of an edge, along one axis
#define EDGE_DISTANCE(a, b, axis, chunkAxis)                                                                           \
    DISTANCE(position.axis - ((vertices[a].axis + vertices[b].axis) >> 1),                                             \
             g_WorldTrackCurrent->chunk->chunkAxis << CHUNK_SHIFT)

// Continues the track through the edge between two vertices
s32 WorldTrackCrossEdge(u8 a, u8 b) {
    WorldTriangle* triangle;
    SVECTOR* vertices;
    s16 fromX;
    s16 fromZ;
    s16 toX;
    s16 toZ;
    s32 result;
    WorldTrackPoint* point;
    u8 edge;

    edge = 0;
    for (triangle = g_WorldTrackCurrent->chunk->triangles;
         triangle < &g_WorldTrackCurrent->chunk->triangles[g_WorldTrackCurrent->chunk->numTriangles] && !edge;
         triangle++) {
        if (triangle != g_WorldTrackCurrent->triangle) {
            if ((a == triangle->vertices[0] && b == triangle->vertices[1]) ||
                (a == triangle->vertices[1] && b == triangle->vertices[0])) {
                edge = EDGE_01;
            } else if ((a == triangle->vertices[1] && b == triangle->vertices[2]) ||
                       (a == triangle->vertices[2] && b == triangle->vertices[1])) {
                edge = EDGE_12;
            } else if ((a == triangle->vertices[2] && b == triangle->vertices[0]) ||
                       (a == triangle->vertices[0] && b == triangle->vertices[2])) {
                edge = EDGE_20;
            }
        }
    }
    triangle--;
    if (edge) {
        if (CAN_CROSS(triangle)) {
            triangle->flags |= TRIANGLE_ON_TRACK;
            point = g_WorldTrackCurrent++;
            result = TRACK_EXTENDED;
            if (g_WorldTrackCurrent < &g_WorldTrack[TRACK_SIZE]) {
                point[1].triangle = triangle;
                point[1].tried = edge;
                point[1].chunk = point->chunk;
            } else {
                result = TRACK_COMPLETE;
            }
        } else {
            result = TRACK_BLOCKED;
        }
    } else if (g_WorldTrackCurrent < &g_WorldTrack[TRACK_SIZE - 1]) {
        vertices = g_WorldTrackCurrent->chunk->vertices;
        fromX = vertices[a].vx;
        fromZ = vertices[a].vz;
        toX = vertices[b].vx;
        toZ = vertices[b].vz;
        g_WorldTrackNextX = g_WorldTrackCurrent->chunk->x;
        g_WorldTrackNextZ = g_WorldTrackCurrent->chunk->z;
        g_WorldTrackNextPosition.vy = 0;
        result = TRACK_NEXT_CHUNK;
        if (fromX < CHUNK_LOW && toX < CHUNK_LOW) {
            if (--g_WorldTrackNextX < 0) {
                g_WorldTrackNextX = WORLD_COLUMNS - 1;
            }
            g_WorldTrackNextPosition.vx = CHUNK_HIGH - 1;
            g_WorldTrackNextPosition.vz = (fromZ + toZ) >> 1;
            g_WorldTrackBorder = BORDER_LEFT;
        } else if (fromZ < CHUNK_LOW && toZ < CHUNK_LOW) {
            if (--g_WorldTrackNextZ < 0) {
                g_WorldTrackNextZ = WORLD_ROWS - 1;
            }
            g_WorldTrackNextPosition.vx = (fromX + toX) >> 1;
            g_WorldTrackNextPosition.vz = CHUNK_HIGH - 1;
            g_WorldTrackBorder = BORDER_TOP;
        } else if (fromX >= CHUNK_HIGH && toX >= CHUNK_HIGH) {
            if (++g_WorldTrackNextX >= WORLD_COLUMNS) {
                g_WorldTrackNextX = 0;
            }
            g_WorldTrackNextPosition.vx = CHUNK_LOW;
            g_WorldTrackNextPosition.vz = (fromZ + toZ) >> 1;
            g_WorldTrackBorder = BORDER_RIGHT;
        } else if (fromZ >= CHUNK_HIGH && toZ >= CHUNK_HIGH) {
            if (++g_WorldTrackNextZ >= WORLD_ROWS) {
                g_WorldTrackNextZ = 0;
            }
            g_WorldTrackNextPosition.vx = (fromX + toX) >> 1;
            g_WorldTrackNextPosition.vz = CHUNK_LOW;
            g_WorldTrackBorder = BORDER_BOTTOM;
        } else {
            result = TRACK_BLOCKED;
        }
    } else {
        result = TRACK_COMPLETE;
    }
    return result;
}

// Picks one of two edges with a common vertex: the nearer one to the crater, else the one farther from the player.
// 1: the first edge
s32 WorldTrackPrefersFirstEdge(u8 a, u8 b, u8 c) {
    VECTOR position;
    SVECTOR* vertices;

    vertices = g_WorldTrackCurrent->chunk->vertices;
    if (g_WorldTrackAroundCrater) {
        position.vx = CRATER_X;
        position.vz = CRATER_Z;
        return EDGE_DISTANCE(a, b, vx, x) + EDGE_DISTANCE(a, b, vz, z) <
               EDGE_DISTANCE(b, c, vx, x) + EDGE_DISTANCE(b, c, vz, z);
    }
    WmGetPosFromPcEntity(&position);
    return EDGE_DISTANCE(a, b, vx, x) + EDGE_DISTANCE(a, b, vz, z) >
           EDGE_DISTANCE(b, c, vx, x) + EDGE_DISTANCE(b, c, vz, z);
}

// Tries the edges of the last triangle, the best one first, and goes back when there is no way
void WorldTrackExtend(void) {
    WorldTriangle* triangle;
    s32 edge;
    s32 result;

    result = TRACK_BLOCKED;
    if (g_WorldTrackCurrent && !g_WorldTrackBorder && (!g_WorldTrackLastTriangle || g_WorldTrackAroundCrater)) {
        triangle = g_WorldTrackCurrent->triangle;
        g_WorldTrackLastTriangle = triangle;
        switch (g_WorldTrackCurrent->tried & EDGE_ALL) {
        case 0:
            edge = WmGetTriangleEdgeFacingCamera(g_WorldTrackCurrent);
            g_WorldTrackCurrent->tried |= edge;
            switch (edge) {
            case EDGE_01:
                result = WorldTrackCrossEdge(triangle->vertices[0], triangle->vertices[1]);
                break;
            case EDGE_12:
                result = WorldTrackCrossEdge(triangle->vertices[1], triangle->vertices[2]);
                break;
            case EDGE_20:
                result = WorldTrackCrossEdge(triangle->vertices[2], triangle->vertices[0]);
                break;
            }
            break;
        case EDGE_12 | EDGE_20:
            g_WorldTrackCurrent->tried = EDGE_ALL;
            result = WorldTrackCrossEdge(triangle->vertices[0], triangle->vertices[1]);
            break;
        case EDGE_01 | EDGE_20:
            g_WorldTrackCurrent->tried = EDGE_ALL;
            result = WorldTrackCrossEdge(triangle->vertices[1], triangle->vertices[2]);
            break;
        case EDGE_01 | EDGE_12:
            g_WorldTrackCurrent->tried = EDGE_ALL;
            result = WorldTrackCrossEdge(triangle->vertices[2], triangle->vertices[0]);
            break;
        case EDGE_20:
            if (WorldTrackPrefersFirstEdge(triangle->vertices[0], triangle->vertices[1], triangle->vertices[2])) {
                g_WorldTrackCurrent->tried = EDGE_01 | EDGE_20;
                result = WorldTrackCrossEdge(triangle->vertices[0], triangle->vertices[1]);
            } else {
                g_WorldTrackCurrent->tried = EDGE_12 | EDGE_20;
                result = WorldTrackCrossEdge(triangle->vertices[1], triangle->vertices[2]);
            }
            break;
        case EDGE_01:
            if (WorldTrackPrefersFirstEdge(triangle->vertices[1], triangle->vertices[2], triangle->vertices[0])) {
                g_WorldTrackCurrent->tried = EDGE_01 | EDGE_12;
                result = WorldTrackCrossEdge(triangle->vertices[1], triangle->vertices[2]);
            } else {
                g_WorldTrackCurrent->tried = EDGE_01 | EDGE_20;
                result = WorldTrackCrossEdge(triangle->vertices[2], triangle->vertices[0]);
            }
            break;
        case EDGE_12:
            if (WorldTrackPrefersFirstEdge(triangle->vertices[2], triangle->vertices[0], triangle->vertices[1])) {
                g_WorldTrackCurrent->tried = EDGE_12 | EDGE_20;
                result = WorldTrackCrossEdge(triangle->vertices[2], triangle->vertices[0]);
            } else {
                g_WorldTrackCurrent->tried = EDGE_01 | EDGE_12;
                result = WorldTrackCrossEdge(triangle->vertices[0], triangle->vertices[1]);
            }
            break;
        case EDGE_ALL:
            if (--g_WorldTrackCurrent < g_WorldTrack) {
                result = TRACK_IMPOSSIBLE;
            }
            break;
        }
    } else if (g_WorldTrackBorder < 0) {
        g_WorldTrackBorder = BORDER_NONE;
        if (--g_WorldTrackCurrent < g_WorldTrack) {
            result = TRACK_IMPOSSIBLE;
        }
    } else {
        g_WorldTrackBorder = BORDER_NONE;
        if (g_WorldTrackCurrent) {
            result = TRACK_COMPLETE;
        }
    }
    if (result == TRACK_COMPLETE || result == TRACK_IMPOSSIBLE) {
        g_WorldTrackEnd = g_WorldTrackCurrent;
        g_WorldTrackCurrent = NULL;
        if (g_WorldTrackEnd >= &g_WorldTrack[TRACK_SIZE]) {
            g_WorldTrackEnd--;
        }
        g_WorldTrackState = result == TRACK_COMPLETE ? TRACK_READY : TRACK_FAILED;
    }
}

#define FIND_EDGE(axis, condition)                                                                                     \
    if (chunk->vertices[triangle->vertices[0]].axis condition &&                                                       \
        chunk->vertices[triangle->vertices[1]].axis condition) {                                                       \
        edge = EDGE_01;                                                                                                \
    } else if (chunk->vertices[triangle->vertices[1]].axis condition &&                                                \
               chunk->vertices[triangle->vertices[2]].axis condition) {                                                \
        edge = EDGE_12;                                                                                                \
    } else if (chunk->vertices[triangle->vertices[2]].axis condition &&                                                \
               chunk->vertices[triangle->vertices[0]].axis condition) {                                                \
        edge = EDGE_20;                                                                                                \
    }

// Continues the track in the next chunk, when that one is ready
void WorldTrackEnterChunk(WorldChunk* chunk) {
    s16 height;
    WorldTriangle* triangle;
    u8 edge;

    if (g_WorldTrackBorder && chunk && g_WorldTrackNextX == chunk->x && g_WorldTrackNextZ == chunk->z) {
        RegisterChunk(chunk);
        if (WorldFindTriangle(chunk, &g_WorldTrackNextPosition, NULL, &height, &triangle, NULL, 0) &&
            CAN_CROSS(triangle)) {
            if (++g_WorldTrackCurrent < &g_WorldTrack[TRACK_SIZE]) {
                edge = 0;
                switch (g_WorldTrackBorder) {
                case BORDER_LEFT:
                    FIND_EDGE(vx, >= CHUNK_HIGH);
                    break;
                case BORDER_TOP:
                    FIND_EDGE(vz, >= CHUNK_HIGH);
                    break;
                case BORDER_RIGHT:
                    FIND_EDGE(vx, < CHUNK_LOW);
                    break;
                case BORDER_BOTTOM:
                    FIND_EDGE(vz, < CHUNK_LOW);
                    break;
                }
                if (!edge) {
                    WmDebugError(0x48);
                }
                g_WorldTrackCurrent->chunk = chunk;
                g_WorldTrackCurrent->triangle = triangle;
                g_WorldTrackCurrent->tried = edge;
                g_WorldTrackBorder = BORDER_NONE;
            } else {
                WmDebugError(0x49);
            }
        } else {
            g_WorldTrackBorder = -1;
        }
    }
}

void WorldTrackStart(s32 event) {
    VECTOR position;
    s32 model;
    s32 index;

    if (g_WorldTrackState != TRACK_READY) {
        return;
    }
    model = WmGetModelIdFromActiveEntity();
    index = model == 41 ? 1 : (model == 42) * 2;
    switch (event) {
    case 1:
        g_WorldTrackPositions[index] = g_WorldTrackEnd;
        g_WorldTrackMoves[index] = MOVE_PLACE | MOVE_NEXT;
        GetTriangleCenter(g_WorldTrackPositions[index], &position);
        WmSetActiveEntityPos(&position);
        break;
    case 2:
        g_WorldTrackPositions[index] = &g_WorldTrack[2] < g_WorldTrackEnd ? &g_WorldTrack[2] : g_WorldTrackEnd;
        g_WorldTrackMoves[index] = MOVE_PLACE | MOVE_FORWARD | MOVE_NEXT;
        GetTriangleCenter(g_WorldTrackPositions[index], &position);
        WmSetActiveEntityPos(&position);
        break;
    case 3:
        g_WorldTrackPositions[index] = g_WorldTrack < g_WorldTrackEnd ? g_WorldTrack : g_WorldTrackEnd;
        WmSetActiveEntityWithModelId(4);
        GetTriangleCenter(g_WorldTrackPositions[index], &position);
        WmSetActiveEntityPos(&position);
        g_WorldTrackMoves[index] = MOVE_PLACE | MOVE_FORWARD | MOVE_NEXT;
        break;
    }
    g_WorldTrackEvent = event;
}

// Moves the actors on the track from triangle to triangle
void WorldTrackMoveActors(void) {
    SVECTOR step;
    VECTOR position;
    VECTOR next;
    s32 i;
    s32 distance;

    for (i = 0; i < 3; i++) {
        if (!g_WorldTrackMoves[i]) {
            continue;
        }
        WmSetActiveEntityWithModelId(g_WorldTrackEvent == 3 ? 4 : i == 1 ? 41 : i == 2 ? 42 : 38);
        WmGetPosFromActiveEntity(&position);
        if (g_WorldTrackMoves[i] & MOVE_PLACE) {
            if (position.vx == 0 && position.vz == 0) {
                GetTriangleCenter(g_WorldTrackPositions[i], &position);
                WmSetActiveEntityPos(&position);
            } else {
                g_WorldTrackMoves[i] += MOVE_WALK - MOVE_PLACE;
            }
        } else if (g_WorldTrackMoves[i] & MOVE_WALK) {
            if (g_WorldTrackMoves[i] & MOVE_NEXT) {
                g_WorldTrackMoves[i] &= ~MOVE_NEXT;
                g_WorldTrackPositions[i] += (g_WorldTrackMoves[i] & MOVE_FORWARD) - 1;
                GetTriangleCenter(g_WorldTrackPositions[i], &g_WorldTrackTargets[i]);
                if (g_WorldTrackPositions[i] > g_WorldTrack && g_WorldTrackPositions[i] < g_WorldTrackEnd) {
                    GetTriangleCenter(g_WorldTrackPositions[i] + (g_WorldTrackMoves[i] & MOVE_FORWARD) - 1, &next);
                    g_WorldTrackTargets[i].vx = (next.vx + g_WorldTrackTargets[i].vx) >> 1;
                    g_WorldTrackTargets[i].vz = (next.vz + g_WorldTrackTargets[i].vz) >> 1;
                }
                g_WorldTrackDirections[i] = (s16)WmGetRotFromEntityToEntity(&position, &g_WorldTrackTargets[i]);
                g_WorldTrackDistances[i] = 0x7FFF;
            }
            step.vx = step.vy = 0;
            step.vz = WALK_SPEED;
            WmSetActiveEntityDirectionAndRot(g_WorldTrackDirections[i]);
            WmRotateVectorByYAngle(&step, g_WorldTrackDirections[i]);
            WmMoveActiveEntity(step.vx, step.vz);
            distance =
                DISTANCE(position.vx, g_WorldTrackTargets[i].vx) + DISTANCE(position.vz, g_WorldTrackTargets[i].vz);
            if (g_WorldTrackDistances[i] < distance) {
                g_WorldTrackMoves[i] =
                    g_WorldTrackMoves[i] & MOVE_FORWARD
                        ? (g_WorldTrackPositions[i] < g_WorldTrackEnd ? g_WorldTrackMoves[i] | MOVE_NEXT : 0)
                    : (g_WorldTrackPositions[i] > &g_WorldTrack[i] + (i > 0)) ? g_WorldTrackMoves[i] | MOVE_NEXT
                                                                              : 0;
            }
            g_WorldTrackDistances[i] = distance;
            if (g_WorldTrackAroundCrater && DISTANCE(position.vx, CRATER_X) + DISTANCE(position.vz, CRATER_Z) < 2000) {
                g_WorldTrackMoves[i] = 0;
            }
            if (!g_WorldTrackMoves[i]) {
                WorldTrackArrive(i);
                if (g_WorldTrackEvent == 2 && (i == 2 || (i == 1 && !WmSetActiveEntityWithModelId(42)))) {
                    WmSetControls(0);
                    WmFadeOut(1, 5);
                }
            }
        }
    }
}
