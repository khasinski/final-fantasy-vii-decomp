//! PSYQ=3.3 CC1=2.6.3
#include "world_private.h"
#include <psxsdk/inline_o.h>

#define BRIDGE_HEIGHT 20000 // of the point the bridge hangs from
#define BRIDGE_LENGTH 3500
#define NUM_BRIDGE_VERTICES 12
#define CHUNK_VERTICES ((SVECTOR*)0x1F800000) // of the chunk that is being drawn
#define DISTANCE(a, b) ((a) - (b) > 0 ? (a) - (b) : (b) - (a))

typedef struct {
    /* 0x0 */ s16 x;
    /* 0x2 */ s16 z;
    /* 0x4 */ s16 angle;
    /* 0x6 */ s16 swing;
    /* 0x8 */ s8 vertices[NUM_BRIDGE_VERTICES]; // -1 ends the list
} WorldBridge;                                  // size: 0x14

extern s32 g_WorldBridgeTime;
extern s32 g_WorldBridgePushX; // moves the player along with the bridge
extern s32 g_WorldBridgePushZ;

WorldBridge* WorldBridgeFind(s16 chunkX, s16 chunkZ);
s32 WorldBridgeIsBlocked(void);
s16 WmGetRotFromVector(s32 x, s32 z);
void WmRotateVectorByYAngle(SVECTOR* vector, s16 angle);
void WmExtractLoopCoordsTopBottomParts(VECTOR* position, SVECTOR* inChunk, s16* chunkX, s16* chunkZ);

// Swings the vertices of a rope bridge and the player who walks on it
void WorldBridgeSwing(s16 chunkX, s16 chunkZ) {
    SVECTOR rotation;
    SVECTOR v;
    VECTOR out;
    VECTOR player;
    MATRIX m;
    WorldBridge* bridge;
    s8* vertex;
    s32 time;
    s32 index;
    s32 swing;

    bridge = WorldBridgeFind(chunkX, chunkZ);
    if (bridge && bridge->swing) {
        time = (g_WorldBridgeTime++ << 6) & 0xFFF;
        rotation.vx = 0;
        rotation.vy = bridge->angle;
        rotation.vz = (bridge->swing * rsin(time)) >> 17;
        RotMatrix(&rotation, &m);
        SetRotMatrix(&m);
        out.vx = out.vz = 0;
        out.vy = BRIDGE_HEIGHT;
        TransMatrix(&m, &out);
        SetTransMatrix(&m);
        for (vertex = bridge->vertices; vertex < &bridge->vertices[NUM_BRIDGE_VERTICES]; vertex++) {
            index = *vertex;
            if (index < 0) {
                break;
            }
            v.vx = 0;
            v.vy = CHUNK_VERTICES[index].vy - BRIDGE_HEIGHT;
            v.vz = 0;
            gte_ldv0(&v);
            gte_rt();
            gte_stlvnl(&out);
            CHUNK_VERTICES[index].vx += out.vx;
            CHUNK_VERTICES[index].vy = out.vy;
            CHUNK_VERTICES[index].vz += out.vz;
        }
        WmGetPosFromPcEntity(&out);
        WmExtractLoopCoordsTopBottomParts(&out, &v, NULL, NULL);
        if (WorldBridgeIsBlocked()) {
            SVECTOR push = {0, 0, 40, 0};

            WmRotateVectorByYAngle(&push, WmGetRotFromVector(bridge->x - v.vx, bridge->z - v.vz));
            g_WorldBridgePushX = push.vx;
            g_WorldBridgePushZ = push.vz;
        } else {
            swing =
                BRIDGE_LENGTH - DISTANCE(v.vx, bridge->x) - DISTANCE(v.vz, bridge->z) < 0
                    ? 0
                    : (bridge->swing * (BRIDGE_LENGTH - DISTANCE(v.vx, bridge->x) - DISTANCE(v.vz, bridge->z))) >> 12;
            rotation.vx = 0;
            rotation.vy = bridge->angle;
            rotation.vz = (swing * rcos(time)) >> 16;
            RotMatrix(&rotation, &m);
            SetRotMatrix(&m);
            v.vx = 0;
            v.vy = out.vy - BRIDGE_HEIGHT;
            v.vz = 0;
            gte_ldv0(&v);
            gte_rt();
            gte_stlvnl(&player);
            g_WorldBridgePushX = player.vx >> 4;
            g_WorldBridgePushZ = player.vz >> 4;
        }
    } else {
        g_WorldBridgePushX = g_WorldBridgePushZ = 0;
    }
}
