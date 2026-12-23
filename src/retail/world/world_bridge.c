//! PSYQ=3.3 CC1=2.6.3
// In the snow storm the player turns around and leaves flags. The rope bridges swing.
#include "world_private.h"
#include <psxsdk/inline_o.h>

#define BRIDGE_HEIGHT 20000 // of the point the bridge hangs from
#define BRIDGE_LENGTH 3500
#define NUM_BRIDGES 3
#define SOUND_BRIDGE 203
#define TERRAIN_BRIDGE 14
#define NUM_FLAGS 3
#define CHUNK_VERTICES ((SVECTOR*)0x1F800000) // of the chunk that is being drawn

extern s32 g_WorldBridgeTime;
extern s32 g_WorldBridgePushX; // moves the player along with the bridge
extern s32 g_WorldBridgePushZ;

extern WorldBridge g_WorldBridges[NUM_BRIDGES];
extern s16 g_WorldSnowFlag; // the next to leave
extern s16 g_WorldSnowTurn;
extern s16 g_WorldSnowTimer;
extern s16 g_WorldSnowGustTime; // at the end of the timer
extern s16 g_WorldSnowPeriod;
extern s16 g_WorldSnowDirection;

void WmFadeStartSnow(s32 fade);
s16 WmGetActiveEntityTotalRot(void);
s32 WmGetRealCamRot(void);
void WmSetActiveEntityDirection(s16 direction);
void WorldActorSetAngle(s16 angle);

void WmSnowReset(s16 flag) {
    g_WorldSnowFlag = flag;
    g_WorldSnowDirection = 0;
    g_WorldSnowPeriod = 0;
    g_WorldSnowGustTime = 0;
    g_WorldSnowTimer = 0;
    g_WorldSnowTurn = 0;
}

s16 WmSnowUpdate(s32 isMoving, s32 leavesFlags) {
    VECTOR position;
    SVECTOR step;
    s32 camera;
    s16 angle;
    s32 elapsed;

    camera = WmGetRealCamRot();
    angle = camera;
    if (g_WorldSnowTimer == g_WorldSnowGustTime) {
        g_WorldSnowDirection = WmGetActiveEntityTotalRot() + camera;
        WmFadeStartSnow(1);
        WmFadeStartSnow(2);
    } else if (g_WorldSnowTimer < g_WorldSnowGustTime) {
        WmSetActiveEntityDirection(g_WorldSnowDirection - camera);
    }
    elapsed = 0;
    if (isMoving || g_WorldSnowTimer < g_WorldSnowGustTime) {
        elapsed = 1;
    }
    g_WorldSnowTimer -= elapsed;
    if (g_WorldSnowTimer <= 0) {
        g_WorldSnowTimer = g_WorldSnowPeriod = WmRandom() + 128;
        g_WorldSnowGustTime = (WmRandom() >> 3) + 64;
        g_WorldSnowTurn = ((WmRandom() & 2) - 1) * 16;
    }
    if (g_WorldSnowTimer >= g_WorldSnowGustTime) {
        if (leavesFlags) {
            if (WmSetActiveEntityWithModelId(g_WorldSnowFlag + MODEL_FLAG) == 0) {
                WmInsertInEntityStructList();
                WmInitActiveEntityStruct(g_WorldSnowFlag + MODEL_FLAG);
            }
            angle = -angle;
            step.vy = 0;
            step.vx = 0;
            step.vz = 300;
            g_WorldSnowFlag = (g_WorldSnowFlag + 1) % NUM_FLAGS;
            WmRotateVectorByYAngle(&step, angle);
            WmGetPosFromPcEntity(&position);
            position.vx = step.vx + position.vx;
            position.vz = step.vz + position.vz;
            WmSetActiveEntityPos(&position);
            WorldActorSetAngle(angle);
            WmSetPcEntityAsActiveEntity();
        }
        if (g_WorldSnowTimer >= g_WorldSnowGustTime) {
            return 0;
        }
    }
    return g_WorldSnowTurn;
}

s16 WmSnowGetNextFlag(void) { return g_WorldSnowFlag; }

void WorldBridgesRestore(u32 saved) {
    g_WorldBridges[0].swing = saved & 0xFF;
    g_WorldBridges[1].swing = (saved >> 8) & 0xFF;
    g_WorldBridges[2].swing = (saved >> 16) & 0xFF;
    g_WorldBridgeTime = saved >> 24;
    g_WorldBridgePushX = g_WorldBridgePushZ = 0;
}

s32 WorldBridgesSave(void) {
    return g_WorldBridges[0].swing | g_WorldBridges[1].swing << 8 | g_WorldBridges[2].swing << 16 |
           g_WorldBridgeTime << 24;
}

WorldBridge* WorldBridgeFind(s16 chunkX, s16 chunkZ) {
    return chunkX == 5 && chunkZ == 18   ? &g_WorldBridges[0]
           : chunkX == 4 && chunkZ == 17 ? &g_WorldBridges[1]
           : chunkX == 4 && chunkZ == 14 ? &g_WorldBridges[2]
                                         : NULL;
}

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

void WorldBridgePush(s32* x, s32* z) {
    if (x != NULL) {
        *x += g_WorldBridgePushX;
    }
    if (z != NULL) {
        *z += g_WorldBridgePushZ;
    }
}

void WmUpdateAmbientSoundTimers(void) {
    VECTOR position;
    s16 chunkX;
    s16 chunkZ;
    WorldBridge* bridge;

    if (WmGetPcEntityTerrainId() == TERRAIN_BRIDGE && (InputReadPads() & (PAD_UP | PAD_DOWN | PAD_LEFT | PAD_RIGHT))) {
        WmGetPosFromPcEntity(&position);
        WmExtractLoopCoordsTopBottomParts(&position, NULL, &chunkX, &chunkZ);
        bridge = WorldBridgeFind(chunkX, chunkZ);
        if (bridge != NULL && bridge->swing < 100) {
            bridge->swing += 10;
        }
        ToggleAmbientSound(SOUND_BRIDGE);
    }
    for (bridge = g_WorldBridges; bridge < &g_WorldBridges[NUM_BRIDGES]; bridge++) {
        if ((bridge->swing -= bridge->swing > 0) == 1) {
            ToggleAmbientSound(-SOUND_BRIDGE);
        }
    }
}
