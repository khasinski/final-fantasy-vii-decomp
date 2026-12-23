//! PSYQ=3.3 COMM=true

#include "highway_private.h"

HighwayRider g_HighwayRiders[6];
u8 g_HighwayArcadeMode;
s32 g_HighwayInputDisabled;
s32 g_HighwayEffectModels[4];
SVECTOR* g_HighwayPath;
s32 g_HighwayPathLen;
u8 g_HighwayPropPatternCount;
s32 g_HighwayOtOffset;
u8* g_HighwayPropData;
s32 g_HighwayPadKeys;
s32 g_HighwayNearestEnemy;
s32 g_HighwayNearestEnemyDist;
s16 g_HighwayPropRepeat[10];
s32 g_HighwayRidersTrackPos;
u8* g_HighwayPropPatterns[256];
SVECTOR* g_HighwayCameraPath;
s32 g_HighwayPadDir;
u8 g_HighwayEnemyCount;
s32 g_HighwayCameraPathEnd;
s32 g_HighwayPadAction;
s32 g_HighwayCameraPathStep;
u8 g_HighwayEnemySpawnDelay;
HighwayBuffer* g_HighwayRidersBuffer;
SVECTOR g_HighwayCameraFixedOffset;
u32 g_HighwayCameraPathPos;
VECTOR g_HighwayCameraOffset;
s32* g_HighwayPathOffsetsCopy;
HighwayPropScript* g_HighwayPropCurrent;
s32 g_HighwayCameraLift;
u16 g_HighwayPropYaw[10];
u8 g_HighwayPropPatternLen[10];
s32 g_HighwayNearestRiderDist;
u8 g_HighwayPropNeedNext[10];
HighwayPropScript* g_HighwayPropScripts[10];
s32 g_HighwayCameraYaw;
s16 g_HighwayPropRecord[10];
u16 g_HighwayPropOffset[10];
u8 g_HighwayCameraMode;
s32 g_HighwayPadReset;
u16 g_HighwayPropFlags[10];
s32 g_HighwayEngineVolume;
s32 g_HighwayEnemyEngineVolume;
u8 g_HighwayPropPatternPos[10];
s32* g_HighwayPathLengthsCopy;
u16 g_HighwayPropPattern[10];
u16 g_HighwayPropHeight[10];

inline void HighwayRiderReset(s32 index);
inline s32 HighwayRiderAngle(HighwayRider* a, HighwayRider* b);
inline s32 HighwayRiderDistance(HighwayRider* a, HighwayRider* b);

void HighwayRidersInit(void) {
    g_HighwayEnemySpawnDelay = 0x78;
    g_HighwayEffectModels[0] = HIGHWAY_MODEL_PLAYER_EFFECT;
    g_HighwayEffectModels[1] = HIGHWAY_MODEL_PLAYER_FLICKER;
    g_HighwayEffectModels[2] = HIGHWAY_MODEL_ENEMY_EFFECT;
    g_HighwayEnemyCount = 0;
    g_HighwayEffectModels[3] = HIGHWAY_MODEL_BOSS_EFFECT;
    HighwayRiderReset(0);
    HighwayRiderReset(1);
    HighwayRiderReset(2);
    HighwayRiderReset(3);
    HighwayRiderReset(4);
    HighwayRiderReset(5);
    HighwayRidersSetup();
}

void HighwayRidersUpdate(s32 trackPos, HighwayBuffer* db) {
    g_HighwayRidersBuffer = db;
    g_HighwayRidersTrackPos = trackPos;
    HighwayEnemiesSpawn();
    HighwayRidersMove();
    HighwayRidersAction();
    HighwayRidersClamp();
    HighwayRidersDraw();
    HighwayRidersDrawEffects();
    HighwayKawaiModelsUpdate();
    HighwayRidersCollide();
}

// Clear a rider and take it off the road.
inline void HighwayRiderReset(s32 index) {
    HighwayRiderState* state;
    s32 i;

    state = &g_HighwayRiders[index].state;
    g_HighwayRiders[index].unused0[0] = 0;
    g_HighwayRiders[index].unused0[1] = 0;
    g_HighwayRiders[index].unused0[2] = 0;
    g_HighwayRiders[index].rotation.vx = 0;
    g_HighwayRiders[index].rotation.vy = 0;
    g_HighwayRiders[index].rotation.vz = 0;
    for (i = LEN(state->raw) - 1; i >= 0; i--) {
        state->raw[i] = 0;
    }
    state->common.status = HIGHWAY_RIDER_INACTIVE;
}

// These two initializers address the state as words. Direct structure stores
// change the instruction schedule, so derive the indices from the field layout.
#define RIDER_PARAM(words, field) (words)[(u32)&((HighwayRiderState*)0)->field / sizeof(s32)]

void HighwayRidersSetup(void) {
    s32* params;

    HighwayRiderReset(0);
    params = g_HighwayRiders[0].state.raw;
    RIDER_PARAM(params, common.status) = HIGHWAY_RIDER_RIDING;
    RIDER_PARAM(params, common.type) = HIGHWAY_RIDER_PLAYER;
    RIDER_PARAM(params, common.allocatedNodes) = 4;
    RIDER_PARAM(params, common.nodeCount) = 2;
    RIDER_PARAM(params, common.vehicleModel) = 1;
    RIDER_PARAM(params, common.riderModel) = 0;
    RIDER_PARAM(params, common.x) = 0;
    RIDER_PARAM(params, common.z) = 0x3E800;
    RIDER_PARAM(params, common.maxZ) = 0xDAC00;
    RIDER_PARAM(params, common.minZ) = 0x1F400;
    RIDER_PARAM(params, common.nodeOtBias[0]) = 0;
    RIDER_PARAM(params, common.nodeOtBias[1]) = 70;
    RIDER_PARAM(params, common.nodeOtBias[2]) = 70;
    RIDER_PARAM(params, common.nodeOtBias[3]) = 70;
    RIDER_PARAM(params, common.frontZ) = 20;
    RIDER_PARAM(params, common.rearZ) = 100;
    RIDER_PARAM(params, common.frontRadius) = 36;
    RIDER_PARAM(params, common.rearRadius) = 36;
    RIDER_PARAM(params, common.acceleration) = 48;
    RIDER_PARAM(params, player.uprightStep) = 48;
    RIDER_PARAM(params, common.enabled) = 1;
    g_HighwayRiders[0].nodes[0] = HighwayNodeAlloc(HIGHWAY_MODEL_NONE, 0, 0, 1, &g_HighwayRootNode, 0, 0, 0, 0, 0, 0);
    g_HighwayRiders[0].nodes[1] = HighwayNodeAlloc(HIGHWAY_MODEL_BIKE, 0, 0, 1, g_HighwayRiders[0].nodes[0], 0, -10,
                                                   85, 0, 0, 0);
    g_HighwayRiders[0].nodes[2] = HighwayNodeAlloc(HIGHWAY_MODEL_PLAYER_FLICKER, 0, 0, 1, g_HighwayRiders[0].nodes[0],
                                                   -80, 0, -40, 0, 0, 0);
    g_HighwayRiders[0].nodes[3] = HighwayNodeAlloc(HIGHWAY_MODEL_NONE, 0, 0, 1, g_HighwayRiders[0].nodes[0], 0, 0, 0,
                                                   0, 0, 0);

    HighwayRiderReset(1);
    params = g_HighwayRiders[1].state.raw;
    RIDER_PARAM(params, common.status) = HIGHWAY_RIDER_RIDING;
    RIDER_PARAM(params, common.type) = HIGHWAY_RIDER_TRUCK;
    RIDER_PARAM(params, common.allocatedNodes) = 3;
    RIDER_PARAM(params, common.nodeCount) = 3;
    if (!g_HighwayArcadeMode) {
        RIDER_PARAM(params, common.vehicleModel) = 2;
        RIDER_PARAM(params, common.riderModel) = 13;
    } else {
        RIDER_PARAM(params, common.vehicleModel) = 17;
        RIDER_PARAM(params, common.riderModel) = HIGHWAY_NO_MODEL;
    }
    RIDER_PARAM(params, common.x) = 0;
    RIDER_PARAM(params, common.z) = 0x9C400;
    RIDER_PARAM(params, common.maxZ) = 0x9C400;
    RIDER_PARAM(params, common.minZ) = 0x5DC00;
    RIDER_PARAM(params, common.nodeOtBias[0]) = 0;
    RIDER_PARAM(params, common.nodeOtBias[1]) = 70;
    RIDER_PARAM(params, common.nodeOtBias[2]) = 75;
    RIDER_PARAM(params, common.enabled) = 1;
    RIDER_PARAM(params, common.steerChance) = 0x800;
    RIDER_PARAM(params, common.acceleration) = 500;
    RIDER_PARAM(params, common.frontZ) = -30;
    RIDER_PARAM(params, common.rearZ) = 100;
    RIDER_PARAM(params, common.frontRadius) = 75;
    RIDER_PARAM(params, common.rearRadius) = 75;
    g_HighwayRiders[1].nodes[0] = HighwayNodeAlloc(HIGHWAY_MODEL_NONE, 0, 0, 1, &g_HighwayRootNode, 0, 0, 0, 0, 0, 0);
    g_HighwayRiders[1].nodes[1] = HighwayNodeAlloc(HIGHWAY_MODEL_TRUCK0, 0, 0, 1, g_HighwayRiders[1].nodes[0], 0, 0, 0,
                                                   0, 0, 0);
    g_HighwayRiders[1].nodes[2] = HighwayNodeAlloc(HIGHWAY_MODEL_TRUCK1, 0, 0, 1, g_HighwayRiders[1].nodes[0], 0, 3,
                                                   -6, 0, 0, 0);

    HighwayRiderReset(5);
    params = g_HighwayRiders[5].state.raw;
    RIDER_PARAM(params, common.status) = HIGHWAY_RIDER_INACTIVE;
    RIDER_PARAM(params, common.type) = HIGHWAY_RIDER_BOSS;
    RIDER_PARAM(params, common.allocatedNodes) = 2;
    RIDER_PARAM(params, common.nodeCount) = 1;
    RIDER_PARAM(params, common.vehicleModel) = 12;
    RIDER_PARAM(params, common.riderModel) = HIGHWAY_NO_MODEL;
    RIDER_PARAM(params, common.x) = 0x3E800;
    RIDER_PARAM(params, common.z) = -7000;
    RIDER_PARAM(params, common.maxZ) = 0x5DC00;
    RIDER_PARAM(params, common.minZ) = 0x1F400;
    RIDER_PARAM(params, common.nodeOtBias[0]) = 0;
    RIDER_PARAM(params, common.nodeOtBias[1]) = 70;
    RIDER_PARAM(params, common.nodeOtBias[2]) = 70;
    RIDER_PARAM(params, common.frontZ) = -80;
    RIDER_PARAM(params, common.rearZ) = 75;
    RIDER_PARAM(params, common.frontRadius) = 132;
    RIDER_PARAM(params, common.rearRadius) = 240;
    RIDER_PARAM(params, common.steerChance) = 0x100;
    RIDER_PARAM(params, boss.chaseChance) = 0x1000;
    RIDER_PARAM(params, common.acceleration) = 250;
    RIDER_PARAM(params, boss.maxSteerFrames) = 30;
    RIDER_PARAM(params, common.hp) = 9999;
    RIDER_PARAM(params, common.maxHp) = 9999;
    RIDER_PARAM(params, common.enabled) = 1;
    g_HighwayRiders[5].nodes[0] = HighwayNodeAlloc(HIGHWAY_MODEL_NONE, 0, 0, 1, &g_HighwayRootNode, 0, 0, 0, 0, 0, 0);
    g_HighwayRiders[5].nodes[1] = HighwayNodeAlloc(HIGHWAY_MODEL_NONE, 0, 0, 1, g_HighwayRiders[5].nodes[0], 0, 0, 0,
                                                   0, 0, 0);
}

void HighwayEnemyInit(s32 index) {
    s32* params;

    params = g_HighwayRiders[index].state.raw;
    RIDER_PARAM(params, common.type) = HIGHWAY_RIDER_ENEMY;
    RIDER_PARAM(params, common.maxZ) = 0xBB800;
    RIDER_PARAM(params, common.minZ) = 0x1F400;
    RIDER_PARAM(params, common.allocatedNodes) = 3;
    g_HighwayEnemyCount++;
    RIDER_PARAM(params, common.nodeOtBias[1]) = 70;
    RIDER_PARAM(params, common.nodeCount) = 2;
    RIDER_PARAM(params, common.nodeOtBias[2]) = 70;
    RIDER_PARAM(params, common.nodeOtBias[0]) = 0;
    RIDER_PARAM(params, common.enabled) = 1;
    RIDER_PARAM(params, common.frontZ) = 20;
    RIDER_PARAM(params, common.rearZ) = 100;
    RIDER_PARAM(params, common.frontRadius) = 36;
    RIDER_PARAM(params, common.rearRadius) = 36;
    RIDER_PARAM(params, common.steerChance) = 0x400;
    RIDER_PARAM(params, enemy.chaseChance) = 0x400;
    RIDER_PARAM(params, common.acceleration) = 450;
    RIDER_PARAM(params, enemy.maxSteerFrames) = 20;
    RIDER_PARAM(params, common.status) = HIGHWAY_RIDER_INACTIVE;
    g_HighwayRiders[index].nodes[0] = HighwayNodeAlloc(HIGHWAY_MODEL_NONE, 0, 0, 1, &g_HighwayRootNode, 0, 0, 0, 0, 0,
                                                       0);
    g_HighwayRiders[index].nodes[1] =
        HighwayNodeAlloc(HIGHWAY_MODEL_BIKE, 0, 0, 1, g_HighwayRiders[index].nodes[0], 0, 0, 120, 0, 0, 0);
    g_HighwayRiders[index].nodes[2] =
        HighwayNodeAlloc(HIGHWAY_MODEL_ENEMY_EFFECT, 0, 0, 1, g_HighwayRiders[index].nodes[0], 0, 0, 0, 0, 0, 0);
    switch (index) {
    case 2:
        RIDER_PARAM(params, common.x) = -0xC800;
        RIDER_PARAM(params, common.z) = -0xBB800;
        break;
    case 3:
        RIDER_PARAM(params, common.x) = 0;
        RIDER_PARAM(params, common.z) = -0xBB800;
        break;
    case 4:
        RIDER_PARAM(params, common.x) = 0xC800;
        RIDER_PARAM(params, common.z) = -0xBB800;
        break;
    }
}

#undef RIDER_PARAM

void HighwayRiderClampHook(void) {}

void HighwayRidersClamp(void) {
    HighwayRiderClamp(0);
    HighwayRiderClamp(1);
    if (g_HighwayRiders[2].state.common.status != HIGHWAY_RIDER_INACTIVE) {
        HighwayRiderClamp(2);
    }
    if (g_HighwayRiders[3].state.common.status != HIGHWAY_RIDER_INACTIVE) {
        HighwayRiderClamp(3);
    }
    if (g_HighwayRiders[4].state.common.status != HIGHWAY_RIDER_INACTIVE) {
        HighwayRiderClamp(4);
    }
    if (g_HighwayRiders[5].state.common.status != HIGHWAY_RIDER_INACTIVE) {
        HighwayRiderClamp(5);
    }
}

void HighwayRiderClamp(s32 index) {
    // Not used, but the frame has the room of these two locals of HighwayRiderMove.
    VECTOR pos;
    VECTOR ahead;
    HighwayRiderState* state;
    s32 limit;
    s32 i;

    state = &g_HighwayRiders[index].state;
    i = (((state->common.z >> 8) + g_HighwayTrackPos) >> 8) % LEN(g_HighwayRoad);
    limit = ((g_HighwayRoad[i].width >> 1) - 0x60) << 8;
    if (index != 5) {
        if (state->common.x > limit) {
            state->common.x = limit;
        }
        if (state->common.x < -limit) {
            state->common.x = -limit;
        }
    } else {
        if (state->common.x > limit - 0x7800) {
            state->common.x = limit - 0x7800;
        }
        if (state->common.x < -limit + 0x7800) {
            state->common.x = -limit + 0x7800;
        }
    }
    if (index == 0) {
        if (state->common.z > state->common.maxZ) {
            state->common.z = state->common.maxZ;
        }
        if (state->common.z < state->common.minZ) {
            state->common.z = state->common.minZ;
        }
    }
}

void HighwayEnemiesSpawn(void) {
    if (!g_HighwayEnemiesDisabled && !g_HighwayEnemySpawnDelay) {
        if (rand() % 60 == 0 && g_HighwayRiders[2].state.common.status == HIGHWAY_RIDER_INACTIVE) {
            HighwayEnemySpawn(2);
        }
        if (rand() % 60 == 0 && g_HighwayRiders[3].state.common.status == HIGHWAY_RIDER_INACTIVE) {
            HighwayEnemySpawn(3);
        }
        if (rand() % 60 == 0 && g_HighwayRiders[4].state.common.status == HIGHWAY_RIDER_INACTIVE) {
            HighwayEnemySpawn(4);
        }
    }
    if (g_HighwayEnemySpawnDelay) {
        g_HighwayEnemySpawnDelay--;
    }
}

void HighwayEnemySpawn(s32 index) {
    HighwayRiderState* state;
    s32 r;
    s32 vehicleModel;

    HighwayRiderReset(index);
    HighwayEnemyInit(index);
    state = &g_HighwayRiders[index].state;
    r = rand() % 3;
    switch (r) {
    case 0:
        state->common.hp = 5;
        state->common.maxHp = 5;
        vehicleModel = index + 1;
        break;
    case 1:
        vehicleModel = index + 7;
        state->common.hp = 60;
        state->common.maxHp = 60;
        break;
    case 2:
        vehicleModel = index + 12;
        state->common.hp = 30;
        state->common.maxHp = 30;
        break;
    default:
        vehicleModel = index + 1;
        state->common.hp = 40;
        state->common.maxHp = 40;
        break;
    }
    state = &g_HighwayRiders[index].state;
    state->common.riderModel = index + 4;
    state->common.status = HIGHWAY_RIDER_RIDING;
    state->common.vehicleModel = vehicleModel;
    state->common.aiMode = r + HIGHWAY_AI_EVASIVE;
}

inline void HighwayDeactivateRider(s32 index) {
    HighwayRiderState* state;
    s32 i;

    state = &g_HighwayRiders[index].state;
    g_HighwayKawaiModels[state->common.vehicleModel].flags = 0;
    g_HighwayKawaiModels[state->common.riderModel].flags = 0;
    state->common.status = HIGHWAY_RIDER_INACTIVE;
    for (i = 0; i < state->common.allocatedNodes; i++) {
        HighwayNodeFree(g_HighwayRiders[index].nodes[i]);
    }
}

void HighwayRidersMove(void) {
    if (g_HighwayRiders[0].state.common.status != HIGHWAY_RIDER_INACTIVE) {
        HighwayRiderMove(0);
    }
    if (g_HighwayRiders[1].state.common.status != HIGHWAY_RIDER_INACTIVE) {
        HighwayRiderMove(1);
    }
    if (g_HighwayRiders[5].state.common.status != HIGHWAY_RIDER_INACTIVE) {
        HighwayRiderMove(5);
    }
    if (g_HighwayRiders[2].state.common.status != HIGHWAY_RIDER_INACTIVE) {
        HighwayEnemyMove(2);
    }
    if (g_HighwayRiders[3].state.common.status != HIGHWAY_RIDER_INACTIVE) {
        HighwayEnemyMove(3);
    }
    if (g_HighwayRiders[4].state.common.status != HIGHWAY_RIDER_INACTIVE) {
        HighwayEnemyMove(4);
    }
}

void HighwayRiderMove(s32 index) {
    VECTOR pos;
    VECTOR ahead;
    HighwayRiderState* state;
    s32 angle;

    state = &g_HighwayRiders[index].state;
    switch (state->common.type) {
    case HIGHWAY_RIDER_PLAYER:
        if (!state->common.onPath) {
            if (!state->player.attackTimer) {
                if (g_HighwayPadAction == HIGHWAY_PAD_ATTACK_LEFT) {
                    state->player.attackTimer = 29;
                }
                if (g_HighwayPadAction == HIGHWAY_PAD_ATTACK_RIGHT) {
                    state->player.attackTimer = -29;
                }
            }
            if (g_HighwayPadDir == 1) {
                angle = 0xA00;
            }
            if (g_HighwayPadDir == 2) {
                angle = 0xC00;
            }
            if (g_HighwayPadDir == 3) {
                angle = 0xE00;
            }
            if (g_HighwayPadDir == 4) {
                angle = 0x800;
            }
            if (g_HighwayPadDir == 6) {
                angle = 0;
            }
            if (g_HighwayPadDir == 7) {
                angle = 0x600;
            }
            if (g_HighwayPadDir == 8) {
                angle = 0x400;
            }
            if (g_HighwayPadDir == 9) {
                angle = 0x200;
            }
            if (state->common.status == HIGHWAY_RIDER_SCRIPTED) {
                g_HighwayInputDisabled = 1;
                if (state->common.x > 0xB400) {
                    g_HighwayPadDir = 4;
                    angle = 0x800;
                }
                if (state->common.x < 0xA500) {
                    g_HighwayPadDir = 6;
                    angle = 0;
                }
            }
            if (g_HighwayPadDir) {
                state->common.velX += (rcos(angle) * 0x658) >> 12;
                state->common.velZ += (rsin(angle) * 0x658) >> 11;
            }
            state->common.velX = state->common.velX * 8 / 10;
            state->common.velZ = state->common.velZ * 8 / 10;
            state->common.x += state->common.velX;
            state->common.z += state->common.velZ;
            if (!g_HighwayPadDir) {
                if (state->player.lean >= 0x400) {
                    state->player.lean -= 0xC00;
                }
                if (state->player.lean < -0x3FF) {
                    state->player.lean += 0xC00;
                }
                if (state->player.lean > -0x400 && state->player.lean < 0x400) {
                    state->player.lean = 0;
                }
            } else {
                state->player.lean += rcos(angle) >> 1;
                if (state->player.lean > 0x4400) {
                    state->player.lean = 0x4400;
                }
                if (state->player.lean < -0x4400) {
                    state->player.lean = -0x4400;
                }
                state->common.leanRadius = ABS(state->player.lean >> 9);
            }
        } else {
            HighwayPathSample(state->common.pathPos, state->common.path, &pos, 1);
            HighwayPathSample(state->common.pathPos + 0x80000, state->common.path, &ahead, 1);
            if (state->common.lastPathX < pos.vx) {
                state->player.tilt += state->common.acceleration * 2;
            }
            if (state->common.lastPathX > pos.vx) {
                state->player.tilt -= state->common.acceleration * 2;
            }
            if (state->player.tilt > 0x200) {
                state->player.tilt = 0x200;
            }
            if (state->player.tilt < -0x200) {
                state->player.tilt = -0x200;
            }
            state->common.x = (pos.vx << 7) + state->common.pathOriginX;
            state->common.z = (pos.vz << 7) + state->common.pathOriginZ;
            state->common.lastPathX = pos.vx;
            if ((state->common.pathPos += 0x10000) > state->common.pathEnd) {
                state->common.onPath = 0;
                state->common.status = HIGHWAY_RIDER_RIDING;
                g_HighwayRiders[0].state.player.crashTimer = 0x49;
                g_HighwayRiders[1].state.truck.finishTimer = 0x31;
                g_HighwayRiders[0].state.common.nodeCount--;
            }
        }
        break;
    case HIGHWAY_RIDER_TRUCK:
        if (!state->common.onPath) {
            if (state->truck.finishTimer) {
                state->common.acceleration = 0;
            }
            if (state->common.z > state->common.maxZ) {
                state->truck.steerTimer = 1;
                state->truck.steerDirection = 0xC00;
            }
            if (state->common.z < state->common.minZ) {
                state->truck.steerTimer = 1;
                state->truck.steerDirection = 0x400;
            }
            if (!state->truck.steerTimer) {
                if (rand() % 4096 < state->common.steerChance) {
                    state->truck.steerTimer = 10;
                    state->truck.steerDirection = rand() % 4096;
                    state->common.velX = state->common.velX * 8 / 10;
                    state->common.velZ = state->common.velZ * 8 / 10;
                }
            } else {
                state->truck.steerTimer--;
                state->common.velX += (rcos(state->truck.steerDirection) * state->common.acceleration) >> 12;
                state->common.velZ += (rsin(state->truck.steerDirection) * state->common.acceleration) >> 11;
                state->common.x += state->common.velX;
                state->common.z += state->common.velZ;
                state->common.pathOriginX = state->common.x;
                state->common.pathOriginZ = state->common.z;
                state->common.velX = state->common.velX * 8 / 10;
                state->common.velZ = state->common.velZ * 8 / 10;
            }
        } else if (state->common.onPath == 1) {
            HighwayPathSample(state->common.pathPos, state->common.path, &pos, 1);
            state->common.x = (pos.vx << 7) + state->common.pathOriginX;
            state->common.z = (pos.vz << 7) + state->common.pathOriginZ;
            if ((state->common.pathPos += 0x10000) > state->common.pathEnd) {
                state->common.onPath = 2;
            }
        }
        break;
    case HIGHWAY_RIDER_BOSS:
        if (!state->common.onPath) {
            if (rand() % 30 == 0) {
                if (!state->boss.effectTimer) {
                    HighwayPlaySfx(SFX_HIGHWAY_SMACK, HIGHWAY_SFX_ACTION, 0);
                }
                state->boss.effectTimer = 3;
            }
            if (state->common.z > state->common.maxZ) {
                state->boss.steerTimer = 1;
                state->boss.direction = 0xC00;
            }
            if (state->common.z < state->common.minZ) {
                state->boss.steerTimer = 1;
                state->boss.direction = 0x400;
            }
            if (!state->boss.steerTimer) {
                if (rand() % 4096 < state->common.steerChance) {
                    if (rand() % 4096 < state->boss.chaseChance) {
                        state->boss.direction = HighwayRiderAngle(&g_HighwayRiders[index], &g_HighwayRiders[1]);
                    } else {
                        state->boss.direction = rand() % 4096;
                    }
                    state->boss.steerTimer = rand() % (state->boss.maxSteerFrames + 1);
                }
            } else {
                state->boss.steerTimer--;
                state->common.velX += (rcos(state->boss.direction) * state->common.acceleration) >> 12;
                state->common.velZ += (rsin(state->boss.direction) * state->common.acceleration) >> 11;
            }
            state->common.velX = state->common.velX * 8 / 10;
            state->common.velZ = state->common.velZ * 8 / 10;
            state->common.x += state->common.velX;
            state->common.z += state->common.velZ;
            state->common.pathOriginX = state->common.x;
            state->common.pathOriginZ = state->common.z;
        } else {
            if (state->common.onPath == 1) {
                HighwayPathSample(state->common.pathPos, state->common.path, &pos, 1);
                state->common.x = (pos.vx << 7) + state->common.pathOriginX;
                state->common.z = (pos.vz << 7) + state->common.pathOriginZ;
                if ((state->common.pathPos += 0x10000) > state->common.pathEnd) {
                    state->common.onPath = 2;
                }
            }
            if (state->boss.animationTick) {
                state->common.vehicleAnimation = 0;
                state->common.overrideVehicleAnimation = 1;
                state->common.vehicleFrame = (state->boss.animationTick >> 2) % 11;
            }
        }
        break;
    }
}

void HighwayEnemyMove(s32 index) {
    // Not used, but the frame has the room of the same locals as in HighwayRiderAction.
    VECTOR pos;
    VECTOR ahead;
    SVECTOR rot;
    SVECTOR aheadRot;
    u8 hits[6];
    VECTOR unused;
    HighwayRiderState* state;

    state = &g_HighwayRiders[index].state;
    if (state->common.status != HIGHWAY_RIDER_INACTIVE) {
        HighwayEnemyAi(index);
        if (state->common.z > state->common.maxZ) {
            state->common.z = state->common.maxZ;
        }
    }
}

void HighwayRidersAction(void) {
    if (g_HighwayRiders[0].state.common.status != HIGHWAY_RIDER_INACTIVE) {
        HighwayRiderAction(0);
    }
    if (g_HighwayRiders[1].state.common.status != HIGHWAY_RIDER_INACTIVE) {
        HighwayRiderAction(1);
    }
    if (g_HighwayRiders[2].state.common.status != HIGHWAY_RIDER_INACTIVE) {
        HighwayRiderAction(2);
    }
    if (g_HighwayRiders[3].state.common.status != HIGHWAY_RIDER_INACTIVE) {
        HighwayRiderAction(3);
    }
    if (g_HighwayRiders[4].state.common.status != HIGHWAY_RIDER_INACTIVE) {
        HighwayRiderAction(4);
    }
    if (g_HighwayRiders[5].state.common.status != HIGHWAY_RIDER_INACTIVE) {
        HighwayRiderAction(5);
    }
}

void HighwayRiderAction(s32 index) {
    VECTOR pos;
    VECTOR ahead;
    SVECTOR rot;
    SVECTOR aheadRot;
    u8 hits[6];
    // Unused locals account for the original stack frame. Their types do not survive in the code.
    VECTOR unused;
    HighwayRiderState* state;
    JetNode* node;
    MATRIX* m;
    HighwayObject* object;
    s16 turn;
    s32 frame;
    s32 i;
    s32 angle;
    u8 hit;
    u8 found;
    u8 inRange;

    state = &g_HighwayRiders[index].state;
    node = g_HighwayRiders[index].nodes[0];
    m = &node->m;
    switch (state->common.type) {
    case HIGHWAY_RIDER_PLAYER:
        state->common.overrideRiderAnimation = 0;
        HighwayTrackSample((state->common.z >> 8) + g_HighwayRidersTrackPos, state->common.x >> 8, &pos, &rot);
        if ((g_HighwayPadKeys & PAD_RIGHT) && state->player.tilt < 0x200) {
            state->player.tilt += state->common.acceleration;
        }
        if ((g_HighwayPadKeys & PAD_LEFT) && state->player.tilt > -0x200) {
            state->player.tilt -= state->common.acceleration;
        }
        if (!g_HighwayPadDir) {
            if (state->player.tilt > state->player.uprightStep) {
                state->player.tilt -= state->player.uprightStep;
            }
            if (-state->player.uprightStep > state->player.tilt) {
                state->player.tilt += state->player.uprightStep;
            }
            if (-state->player.uprightStep < state->player.tilt && state->player.tilt < state->player.uprightStep) {
                state->player.tilt = 0;
            }
        }
        if (state->player.attackTimer) {
            state->common.overrideRiderAnimation = 1;
            if (state->player.attackTimer > 0) {
                state->player.attackTimer--;
                state->common.riderAnimation = 2;
                state->common.riderFrame = 29 - state->player.attackTimer;
            }
            if (state->player.attackTimer < 0) {
                state->player.attackTimer++;
                state->common.riderAnimation = 3;
                state->common.riderFrame = state->player.attackTimer + 29;
            }
            inRange = state->player.attackTimer >= -22 && state->player.attackTimer <= -11;
            if (state->player.attackTimer >= 11 && state->player.attackTimer <= 19) {
                inRange = 1;
            }
            found = 0;
            if (inRange) {
                hits[2] = 0;
                hits[3] = 0;
                hits[4] = 0;
                HighwaySetSlotVolume(g_HighwayEngineVolume, HIGHWAY_SFX_ACTION);
                HighwayPlaySfx(SFX_SWORD_MISS, HIGHWAY_SFX_ACTION, 14);
                HighwaySetSlotPitch(0, HIGHWAY_SFX_ACTION);
                for (i = 2; i < 6; i++) {
                    if ((u32)g_HighwayRiders[i].state.common.status < HIGHWAY_RIDER_CRASHED &&
                        HighwayRiderDistance(&g_HighwayRiders[0], &g_HighwayRiders[i]) < 160) {
                        angle = HighwayRiderAngle(&g_HighwayRiders[0], &g_HighwayRiders[i]);
                        hit = 0;
                        if (angle < 0) {
                            angle += 0x1000;
                        }
                        if (state->player.attackTimer < 0) {
                            hit = angle >= 1 && angle <= 0x383;
                            if (angle >= 0xE71 && angle <= 0xFFF) {
                                hit = 1;
                            }
                        }
                        if (state->player.attackTimer > 0 && angle >= 0x47D && angle <= 0x98F) {
                            hit = 1;
                        }
                        if (hit == 1) {
                            hits[i] = 1;
                            found = 1;
                        }
                    }
                }
                if (found == 1) {
                    HighwaySetSlotVolume(g_HighwayEngineVolume, HIGHWAY_SFX_ACTION);
                    HighwayPlaySfx(SFX_SWORD_HIT, HIGHWAY_SFX_ACTION, -30);
                    HighwaySetSlotPitch(0, HIGHWAY_SFX_ACTION);
                    for (i = 2; i < 5; i++) {
                        if (hits[i] == 1) {
                            HighwayRiderDamage(i, 50);
                        }
                    }
                }
            }
        }
        if (!state->player.crashTimer) {
            turn = state->player.tilt;
            if (rand() % 10 == 0) {
                state->player.flickerVisible = 1;
            }
            if (rand() % 30 == 0) {
                if (!state->player.effectTimer) {
                    HighwayPlaySfx(SFX_HIGHWAY_SMACK, HIGHWAY_SFX_ACTION, 0);
                }
                state->player.effectTimer = 3;
            }
        } else {
            turn = 0;
            if (state->player.crashTimer >= 2) {
                state->player.crashTimer--;
            }
            state->common.overrideRiderAnimation = 1;
            state->common.riderAnimation = 6;
            state->common.overrideVehicleAnimation = 1;
            state->common.vehicleAnimation = 1;
            state->common.riderFrame = 0x49 - state->player.crashTimer;
            state->common.vehicleFrame = 0x49 - state->player.crashTimer;
        }
        rot.vz += turn;
        if (turn > -50 && turn < 50) {
            turn = 0;
        }
        frame = (turn >> 4) + (state->player.lean >> 10) + 18;
        if (frame < 1) {
            frame = 1;
        } else if (frame > 36) {
            frame = 36;
        }
        if (turn && !state->common.overrideVehicleAnimation && !state->player.attackTimer) {
            state->common.overrideRiderAnimation = 1;
            state->common.riderAnimation = 1;
            state->common.riderFrame = frame;
        }
        m->t[0] = pos.vx;
        m->t[1] = pos.vy;
        m->t[2] = pos.vz;
        RotMatrixYXZ(&rot, m);
        break;
    case HIGHWAY_RIDER_TRUCK:
        HighwayTrackSample((state->common.z >> 8) + g_HighwayRidersTrackPos, state->common.x >> 8, &pos, &rot);
        HighwayTrackSample(
            (state->common.z >> 8) + g_HighwayRidersTrackPos + 4000, state->common.x >> 8, &ahead, &aheadRot);
        if (state->common.status == HIGHWAY_RIDER_HIT) {
            if (--state->truck.hitTimer == -1) {
                state->common.status = HIGHWAY_RIDER_RIDING;
            }
            state->common.vehicleAnimation = 3;
            state->common.overrideVehicleAnimation = 1;
            state->common.vehicleFrame = 18 - state->truck.hitTimer;
        }
        if (state->truck.finishTimer >= 2) {
            if (state->truck.finishTimer >= 3) {
                state->truck.finishTimer--;
            }
            state->common.overrideVehicleAnimation = 1;
            state->common.vehicleAnimation = 2;
            state->common.overrideRiderAnimation = 1;
            state->common.riderAnimation = 1;
            state->common.vehicleFrame = 49 - state->truck.finishTimer;
            state->common.riderFrame = 49 - state->truck.finishTimer;
        }
        turn = aheadRot.vy - rot.vy;
        if (turn > 0x800) {
            turn -= 0x1000;
        }
        if (turn < -0x800) {
            turn += 0x1000;
        }
        if (turn < -10 || turn > 10) {
            frame = -(turn >> 4) + 10;
            if (frame < 1) {
                frame = 1;
            }
            if (frame > 18) {
                frame = 18;
            }
            state->common.overrideVehicleAnimation = 1;
            state->common.vehicleAnimation = 1;
            state->common.vehicleFrame = frame;
        }
        rot.vz += -turn >> 1;
        m->t[0] = pos.vx;
        m->t[1] = pos.vy;
        m->t[2] = pos.vz;
        RotMatrixYXZ(&rot, m);
        break;
    case HIGHWAY_RIDER_BOSS:
        HighwayTrackSample((state->common.z >> 8) + g_HighwayRidersTrackPos, state->common.x >> 8, &pos, &rot);
        node->m.t[0] = pos.vx;
        node->m.t[1] = pos.vy;
        node->m.t[2] = pos.vz;
        RotMatrixYXZ(&rot, m);
        break;
    case HIGHWAY_RIDER_ENEMY:
        HighwayTrackSample(
            (state->common.z >> 8) + g_HighwayRidersTrackPos + 4000, state->common.x >> 8, &ahead, &aheadRot);
        HighwayTrackSample((state->common.z >> 8) + g_HighwayRidersTrackPos, state->common.x >> 8, &pos, &rot);
        turn = (aheadRot.vy - rot.vy) >> 1;
        if (turn > 0x800) {
            turn -= 0x1000;
        }
        if (turn < -0x800) {
            turn += 0x1000;
        }
        frame = (turn >> 4) + 9;
        rot.vz += turn << 1;
        if (frame < 1) {
            frame = 1;
        }
        if (frame > 17) {
            frame = 17;
        }
        if (turn && !state->common.overrideRiderAnimation) {
            state->common.overrideRiderAnimation = 1;
            state->common.riderAnimation = 1;
            state->common.riderFrame = frame;
        }
        if (state->common.status == HIGHWAY_RIDER_HIT) {
            if (--state->enemy.hitTimer == -1) {
                state->common.status = HIGHWAY_RIDER_RIDING;
            }
            state->common.riderAnimation = 2;
            state->common.overrideRiderAnimation = 1;
            state->common.overrideVehicleAnimation = 1;
            state->common.vehicleAnimation = 1;
            state->common.riderFrame = 28 - state->enemy.hitTimer;
            state->common.vehicleFrame = 28 - state->enemy.hitTimer;
        }
        if (state->common.status == HIGHWAY_RIDER_CRASHED) {
            if (--state->enemy.crashTimer == -1) {
                HighwayDeactivateRider(index);
            }
            state->common.overrideRiderAnimation = 1;
            state->common.overrideVehicleAnimation = 1;
            state->common.riderAnimation = state->enemy.crashVariant + 3;
            state->common.riderFrame = 59 - state->enemy.crashTimer;
            state->common.vehicleFrame = 59 - state->enemy.crashTimer;
            state->common.vehicleAnimation = state->enemy.crashVariant + 2;
            state->enemy.crashSpeed += 0x200;
            state->common.z -= state->enemy.crashSpeed;
            object = HighwayObjectSpawn(pos.vx, pos.vy, pos.vz, HIGHWAY_OBJECT_CRASH_FLASH, HIGHWAY_MODEL_CRASH_FLASH);
            object->rotation.vx = rot.vx;
            object->rotation.vy = rot.vy;
            object->rotation.vz = rot.vz;
        }
        m->t[0] = pos.vx;
        m->t[1] = pos.vy;
        m->t[2] = pos.vz;
        RotMatrixYXZ(&rot, m);
        break;
    }
}

void HighwayRidersDraw(void) {
    if (g_HighwayRiders[0].state.common.status != HIGHWAY_RIDER_INACTIVE) {
        HighwayRiderDraw(0);
    }
    if (g_HighwayRiders[1].state.common.status != HIGHWAY_RIDER_INACTIVE) {
        HighwayRiderDraw(1);
    }
    if (g_HighwayRiders[2].state.common.status != HIGHWAY_RIDER_INACTIVE) {
        HighwayRiderDraw(2);
    }
    if (g_HighwayRiders[3].state.common.status != HIGHWAY_RIDER_INACTIVE) {
        HighwayRiderDraw(3);
    }
    if (g_HighwayRiders[4].state.common.status != HIGHWAY_RIDER_INACTIVE) {
        HighwayRiderDraw(4);
    }
    if (g_HighwayRiders[5].state.common.status != HIGHWAY_RIDER_INACTIVE) {
        HighwayRiderDraw(5);
    }
}

void HighwayRiderDraw(s32 index) {
    HighwayRiderState* state;
    HighwayKawaiState* vehicle;
    HighwayKawaiState* rider;
    s32 riderModel;
    s32 vehicleModel;
    s32 i;
    // Unused locals account for the original stack frame. Their types do not survive in the code.
    MATRIX unused;

    state = &g_HighwayRiders[index].state;
    riderModel = state->common.riderModel;
    vehicleModel = state->common.vehicleModel;
    rider = &g_HighwayKawaiStates[riderModel];
    vehicle = &g_HighwayKawaiStates[vehicleModel];
    for (i = 1; i < state->common.nodeCount; i++) {
        HighwayDrawNode(
            g_HighwayBufferPtr, g_HighwayRiders[index].nodes[i], state->common.nodeOtBias[i] + g_HighwayOtOffset, 0);
    }
    if (vehicleModel != HIGHWAY_NO_MODEL) {
        if (!state->common.overrideVehicleAnimation) {
            vehicle->frame++;
            vehicle->animation = 0;
            vehicle->frame = vehicle->frame % vehicle->lastFrame[0];
        } else {
            vehicle->animation = state->common.vehicleAnimation;
            vehicle->frame = state->common.vehicleFrame;
            state->common.overrideVehicleAnimation = 0;
        }
        HighwayNodeViewMatrix(
            g_HighwayBufferPtr, g_HighwayRiders[index].nodes[0], &g_HighwayKawaiStates[vehicleModel].m);
        if (HighwaySphereInsidePlanes(
                (VECTOR*)g_HighwayKawaiStates[vehicleModel].m.t,
                g_HighwayModelTable[HIGHWAY_MODEL_RIDER_SIZE]->radius)) {
            g_HighwayKawaiModels[vehicleModel].flags = 1;
        } else {
            g_HighwayKawaiModels[vehicleModel].flags = 0;
        }
    }
    if (riderModel != HIGHWAY_NO_MODEL) {
        if (!state->common.overrideRiderAnimation) {
            rider->frame++;
            rider->animation = 0;
            rider->frame = rider->frame % rider->lastFrame[0];
        } else {
            rider->animation = state->common.riderAnimation;
            rider->frame = state->common.riderFrame;
            state->common.overrideRiderAnimation = 0;
        }
        HighwayNodeViewMatrix(g_HighwayBufferPtr, g_HighwayRiders[index].nodes[0], &g_HighwayKawaiStates[riderModel].m);
        if (HighwaySphereInsidePlanes(
                (VECTOR*)g_HighwayKawaiStates[vehicleModel].m.t,
                g_HighwayModelTable[HIGHWAY_MODEL_RIDER_SIZE]->radius)) {
            g_HighwayKawaiModels[riderModel].flags = 1;
        } else {
            g_HighwayKawaiModels[riderModel].flags = 0;
        }
    }
}

void HighwayRidersDrawEffects(void) {
    if (g_HighwayRiders[0].state.common.status != HIGHWAY_RIDER_INACTIVE) {
        HighwayRiderDrawEffects(0);
    }
    if (g_HighwayRiders[1].state.common.status != HIGHWAY_RIDER_INACTIVE) {
        HighwayRiderDrawEffects(1);
    }
    if (g_HighwayRiders[2].state.common.status != HIGHWAY_RIDER_INACTIVE) {
        HighwayRiderDrawEffects(2);
    }
    if (g_HighwayRiders[3].state.common.status != HIGHWAY_RIDER_INACTIVE) {
        HighwayRiderDrawEffects(3);
    }
    if (g_HighwayRiders[4].state.common.status != HIGHWAY_RIDER_INACTIVE) {
        HighwayRiderDrawEffects(4);
    }
    if (g_HighwayRiders[5].state.common.status != HIGHWAY_RIDER_INACTIVE) {
        HighwayRiderDrawEffects(5);
    }
}

void HighwayRiderDrawEffects(s32 index) {
    HighwayRiderState* state;

    state = &g_HighwayRiders[index].state;
    switch (state->common.type) {
    case HIGHWAY_RIDER_PLAYER:
        if (state->player.effectTimer) {
            state->player.effectTimer--;
            g_HighwayRiders[index].nodes[3]->model =
                g_HighwayModelTable[g_HighwayEffectModels[0] - state->player.effectTimer];
            HighwayDrawNode(g_HighwayBufferPtr, g_HighwayRiders[index].nodes[3],
                            state->common.nodeOtBias[3] + g_HighwayOtOffset, 0);
        }
        if (state->player.flickerVisible) {
            state->player.flickerVisible = 0;
            state->player.flickerFrame = (state->player.flickerFrame + 1) % 3;
            g_HighwayRiders[index].nodes[2]->model =
                g_HighwayModelTable[g_HighwayEffectModels[1] + state->player.flickerFrame];
            HighwayDrawNode(g_HighwayBufferPtr, g_HighwayRiders[index].nodes[2],
                            state->common.nodeOtBias[2] + g_HighwayOtOffset, 0);
        }
        break;
    case HIGHWAY_RIDER_ENEMY:
        if (state->enemy.effectTimer) {
            state->enemy.effectTimer--;
            g_HighwayRiders[index].nodes[2]->model =
                g_HighwayModelTable[g_HighwayEffectModels[2] - state->enemy.effectTimer];
            HighwayDrawNode(g_HighwayBufferPtr, g_HighwayRiders[index].nodes[2],
                            state->common.nodeOtBias[2] + g_HighwayOtOffset, 0);
        }
        break;
    case HIGHWAY_RIDER_BOSS:
        if (state->boss.effectTimer) {
            state->boss.effectTimer--;
            g_HighwayRiders[index].nodes[1]->model =
                g_HighwayModelTable[g_HighwayEffectModels[3] - state->boss.effectTimer];
            HighwayDrawNode(g_HighwayBufferPtr, g_HighwayRiders[index].nodes[1],
                            state->common.nodeOtBias[2] + g_HighwayOtOffset, 0);
        }
        break;
    }
}

// Angle on the XZ plane from rider a to rider b.
inline s32 HighwayRiderAngle(HighwayRider* a, HighwayRider* b) {
    s32 dx;
    s32 dz;

    dx = b->state.common.x - a->state.common.x;
    dz = b->state.common.z - a->state.common.z;
    return ratan2(dz, dx);
}

// Distance between the nodes of rider a and rider b.
inline s32 HighwayRiderDistance(HighwayRider* a, HighwayRider* b) {
    JetNode* na;
    JetNode* nb;
    s32 dx;
    s32 dy;
    s32 dz;

    nb = b->nodes[0];
    na = a->nodes[0];
    dx = nb->m.t[0] - na->m.t[0];
    dy = nb->m.t[1] - na->m.t[1];
    dz = nb->m.t[2] - na->m.t[2];
    return SquareRoot0(dx * dx + dy * dy + dz * dz);
}

void HighwayRiderEndpoints(s16 index, SVECTOR* front, SVECTOR* back, s16* outDiff) {
    SVECTOR frontOfs;
    SVECTOR backOfs;
    s32 x0; // never initialised
    s32 x1; // never initialised
    s32 d;
    s32 frontZ;
    s32 backZ;

    frontZ = g_HighwayRiders[index].state.common.frontZ;
    backZ = g_HighwayRiders[index].state.common.rearZ;
    frontOfs.vx = 0;
    frontOfs.vy = 0;
    backOfs.vx = 0;
    backOfs.vy = 0;
    frontOfs.vz = frontZ;
    backOfs.vz = backZ;
    d = x0 - x1;
    *outDiff = (d < 0 ? -d : d) >> 2;
    ApplyMatrixSV(&g_HighwayRiders[index].nodes[0]->m, &frontOfs, front);
    ApplyMatrixSV(&g_HighwayRiders[index].nodes[0]->m, &backOfs, back);
    front->vx += g_HighwayRiders[index].nodes[0]->m.t[0];
    front->vy += g_HighwayRiders[index].nodes[0]->m.t[1];
    front->vz += g_HighwayRiders[index].nodes[0]->m.t[2];
    back->vx += g_HighwayRiders[index].nodes[0]->m.t[0];
    back->vy += g_HighwayRiders[index].nodes[0]->m.t[1];
    back->vz += g_HighwayRiders[index].nodes[0]->m.t[2];
}

void HighwayRidersCollide(void) {
    VECTOR pos;
    SVECTOR rot;
    SVECTOR a0;
    SVECTOR a1;
    SVECTOR b0;
    SVECTOR b1;
    s16 ha;
    s16 hb;
    HighwayRiderState* sa;
    HighwayRiderState* sb;
    s32 radius;
    s32 angle;
    s16 i;
    s16 j;
    s32 count;

    for (i = 0, count = LEN(g_HighwayRiders); i < count; i++) {
        sa = &g_HighwayRiders[i].state;
        if (sa->common.status == HIGHWAY_RIDER_INACTIVE) {
            continue;
        }
        HighwayRiderEndpoints(i, &a0, &a1, &ha);
        for (j = i + 1; j < count; j++) {
            sb = &g_HighwayRiders[j].state;
            if (sb->common.status == HIGHWAY_RIDER_INACTIVE) {
                continue;
            }
            HighwayRiderEndpoints(j, &b0, &b1, &hb);
            HighwayTrackSample(g_HighwayRidersTrackPos + sb->common.z, sb->common.x, &pos, &rot);
            angle = 0xFFFF;
            radius = sa->common.frontRadius + sb->common.frontRadius + sa->common.leanRadius + sb->common.leanRadius;
            if (SquareRoot0((b0.vx - a0.vx) * (b0.vx - a0.vx) + (b0.vy - a0.vy) * (b0.vy - a0.vy) +
                            (b0.vz - a0.vz) * (b0.vz - a0.vz)) < radius) {
                angle = ratan2(b0.vz - a0.vz, b0.vx - a0.vx) - 0x800 + rot.vy;
            }
            if (angle == 0xFFFF) {
                radius = sa->common.rearRadius + sb->common.frontRadius + sa->common.leanRadius + sb->common.leanRadius;
                if (SquareRoot0((b0.vx - a1.vx) * (b0.vx - a1.vx) + (b0.vy - a1.vy) * (b0.vy - a1.vy) +
                                (b0.vz - a1.vz) * (b0.vz - a1.vz)) < radius) {
                    angle = ratan2(b0.vz - a1.vz, b0.vx - a1.vx) - 0x800 + rot.vy;
                }
            }
            if (angle == 0xFFFF) {
                radius = sa->common.frontRadius + sb->common.rearRadius + sa->common.leanRadius + sb->common.leanRadius;
                if (SquareRoot0((b1.vx - a0.vx) * (b1.vx - a0.vx) + (b1.vy - a0.vy) * (b1.vy - a0.vy) +
                                (b1.vz - a0.vz) * (b1.vz - a0.vz)) < radius) {
                    angle = ratan2(b1.vz - a0.vz, b1.vx - a0.vx) - 0x800 + rot.vy;
                }
            }
            if (angle == 0xFFFF) {
                radius = sa->common.rearRadius + sb->common.rearRadius + sa->common.leanRadius + sb->common.leanRadius;
                if (SquareRoot0((b1.vx - a1.vx) * (b1.vx - a1.vx) + (b1.vy - a1.vy) * (b1.vy - a1.vy) +
                                (b1.vz - a1.vz) * (b1.vz - a1.vz)) < radius) {
                    angle = ratan2(b1.vz - a1.vz, b1.vx - a1.vx) - 0x800 + rot.vy;
                }
            }
            if (angle != 0xFFFF) {
                HighwayRiderCollision(i, j, angle);
            }
        }
    }
}

void HighwayRiderCollision(s16 a, s16 b, s32 angle) {
    s32 playSfx;
    s32 sn;
    s32 cs;
    s32 x;
    s32 z;

    playSfx = 0;
    if (!a) {
        playSfx = b != 1;
    }
    if (a == 1 && b != a) {
        playSfx = 1;
    }
    if (playSfx == 1) {
        HighwayPlaySfx(SFX_HOLLOW_METAL, HIGHWAY_SFX_ACTION, 5);
        HighwaySetSlotVolume(0x6F, HIGHWAY_SFX_ACTION);
        HighwaySetSlotPitch(0, HIGHWAY_SFX_ACTION);
    }
    angle %= 0x1000;
    if (angle < 0) {
        angle += 0x1000;
    }
    sn = rsin(angle) * 5000;
    z = sn >> 11;
    cs = rcos(angle) * 5000;
    x = cs >> 12;
    if (a) {
        g_HighwayRiders[a].state.common.velX = x;
        g_HighwayRiders[a].state.common.velZ = z;
    } else {
        g_HighwayRiders[0].state.common.velX = cs >> 13;
        g_HighwayRiders[0].state.common.velZ = sn >> 12;
    }
    g_HighwayRiders[b].state.common.velX = -x;
    g_HighwayRiders[b].state.common.velZ = -z;
    if (a >= 2 && b == 5) {
        g_HighwayRiders[a].state.common.velX = x * 2;
        g_HighwayRiders[a].state.common.velZ = z * 2;
        g_HighwayRiders[5].state.common.velX = 0;
        g_HighwayRiders[5].state.common.velZ = 0;
    }
    if (g_HighwayRiders[b].state.common.status == HIGHWAY_RIDER_CRASHED &&
        g_HighwayRiders[a].state.common.status != HIGHWAY_RIDER_CRASHED && a >= 2 && b >= 2) {
        HighwayRiderDamage(a, 15);
    }
    if (g_HighwayRiders[a].state.common.status == HIGHWAY_RIDER_CRASHED &&
        g_HighwayRiders[b].state.common.status != HIGHWAY_RIDER_CRASHED && a >= 2 && b >= 2) {
        HighwayRiderDamage(b, 15);
    }
    if (a == 1 && b) {
        HighwayTruckHit(b, angle);
    }
    if (!a) {
        if (b != 1) {
            HighwayGaugeDamage(0, 0x40);
        }
        if (g_HighwayRiders[b].state.common.status != HIGHWAY_RIDER_CRASHED && b != 1) {
            HighwayRiderDamage(b, 1);
        }
    }
    if (b == 5) {
        HighwayRiderDamage(a, 20);
    }
}

void HighwayRiderDamage(s32 index, s32 damage) {
    HighwayRiderState* state;

    state = &g_HighwayRiders[index].state;
    switch (state->common.type) {
    case HIGHWAY_RIDER_TRUCK:
        HighwayRiderAngle(&g_HighwayRiders[index], &g_HighwayRiders[1]);
        state->common.status = HIGHWAY_RIDER_HIT;
        state->truck.hitTimer = 18;
        break;
    case HIGHWAY_RIDER_ENEMY:
        if (state->common.hp <= 0) {
            g_HighwayScore += 500;
            HighwayPlaySfx(SFX_HIGHWAY_ROAD_SCRAPE, HIGHWAY_SFX_CRASH, 10);
            state->common.status = HIGHWAY_RIDER_CRASHED;
            state->enemy.crashVariant = rand() % 3;
            state->enemy.crashTimer = 59;
            state->enemy.crashSpeed = 0;
            state->common.nodeCount--;
            if (g_HighwayEnemyCount != 1 && g_HighwayCameraMode == HIGHWAY_CAMERA_FOLLOW) {
                HighwayCameraSetPath(rand() % 2 + 3, HIGHWAY_CAMERA_PATH, 40000);
            }
            g_HighwayEnemyCount--;
        } else {
            state->common.hp -= damage;
            state->common.status = HIGHWAY_RIDER_HIT;
            state->enemy.hitTimer = 28;
            if (g_HighwayRiders[index].state.common.riderModel != HIGHWAY_NO_MODEL) {
                g_HighwayKawaiStates[g_HighwayRiders[index].state.common.riderModel].flash = 0xFF;
            }
        }
        break;
    case HIGHWAY_RIDER_PLAYER:
        break;
    }
}

// The original passes `index`, but the function does not use it.
void HighwayTruckHit(s32 index, s32 angle) {
    if (g_HighwayScore) {
        g_HighwayScore -= 50;
    }
    angle += 0x800;
    angle %= 0x1000;
    if (angle >= 0 && angle < 0x400) {
        HighwayGaugeDamage(2, 400);
    }
    if (angle >= 0x400 && angle < 0x800) {
        HighwayGaugeDamage(3, 400);
    }
    if (angle >= 0x800 && angle < 0xC00) {
        HighwayGaugeDamage(1, 400);
    }
    if (angle >= 0xC00 && angle < 0x1000) {
        HighwayGaugeDamage(4, 400);
    }
    g_HighwayKawaiStates[g_HighwayRiders[1].state.common.vehicleModel].flash = 0xFF;
}

void HighwayRiderSetPath(s32 index, u8 pathIndex) {
    HighwayRiderState* state;

    state = &g_HighwayRiders[index].state;
    HighwayPathLoad(pathIndex);
    state->common.onPath = 1;
    state->common.pathPos = 0;
    state->common.path = g_HighwayPath;
    state->common.pathEnd = ((g_HighwayPathLen - 1) << 16) - 1;
}

// Speed up in the direction of the enemy, lose a fifth of the speed and move.
#define MOVE_ENEMY(state, speed)                                                                                       \
    {                                                                                                                  \
        state->common.velX = ((rcos(state->enemy.direction) * speed) >> 12) + state->common.velX;                      \
        state->common.velZ = ((rsin(state->enemy.direction) * speed) >> 11) + state->common.velZ;                      \
        state->common.velX = state->common.velX * 8 / 10;                                                              \
        state->common.velZ = state->common.velZ * 8 / 10;                                                              \
        state->common.x += state->common.velX;                                                                         \
        state->common.z += state->common.velZ;                                                                         \
    }

void HighwayEnemyAi(s32 index) {
    HighwayRiderState* state;
    s32 speed;
    s32 toTruck;
    s32 toPlayer;
    s32 dist;

    state = &g_HighwayRiders[index].state;
    if (state->enemy.retreating) {
        speed = 4000;
        state->enemy.direction = 0xC00;
        MOVE_ENEMY(state, speed);
        if (state->common.z < -5000) {
            HighwayDeactivateRider(index);
        }
        return;
    }
    switch (state->common.aiMode) {
    case HIGHWAY_AI_EVASIVE:
        speed = state->common.status != HIGHWAY_RIDER_HIT ? 1000 : 0;
        toTruck = HighwayRiderAngle(&g_HighwayRiders[index], &g_HighwayRiders[1]);
        toPlayer = HighwayRiderAngle(&g_HighwayRiders[index], &g_HighwayRiders[0]);
        HighwayRiderDistance(&g_HighwayRiders[index], &g_HighwayRiders[1]);
        dist = HighwayRiderDistance(&g_HighwayRiders[index], &g_HighwayRiders[0]);
        switch (g_HighwayEnemyCount) {
        case 1:
            state->enemy.direction = toTruck;
        case 2:
            state->enemy.direction = toTruck;
        case 3:
            speed = 1000;
            state->enemy.direction = toTruck;
            break;
        }
        if (dist < 500 && g_HighwayRiders[0].state.player.attackTimer) {
            speed = 1300;
            state->enemy.direction = toPlayer + 0x800;
        }
        if (state->common.minZ > state->common.z) {
            speed = 2000;
            state->enemy.direction = 0x400;
        }
        MOVE_ENEMY(state, speed);
        break;
    case HIGHWAY_AI_DIRECT:
        speed = state->common.status != HIGHWAY_RIDER_HIT ? 800 : 0;
        state->enemy.direction = HighwayRiderAngle(&g_HighwayRiders[index], &g_HighwayRiders[1]);
        if (state->common.minZ > state->common.z) {
            speed = 2000;
            state->enemy.direction = 0x400;
        }
        MOVE_ENEMY(state, speed);
        break;
    case HIGHWAY_AI_ERRATIC:
        speed = state->common.status != HIGHWAY_RIDER_HIT ? 800 : 0;
        toTruck = HighwayRiderAngle(&g_HighwayRiders[index], &g_HighwayRiders[1]);
        toPlayer = HighwayRiderAngle(&g_HighwayRiders[index], &g_HighwayRiders[0]);
        if (!state->enemy.aiTimer && !(rand() % 100)) {
            state->enemy.aiTimer = rand() % 90;
        }
        if (!state->enemy.aiTimer) {
            state->enemy.direction = toTruck;
        } else {
            state->enemy.direction = toPlayer + 0x200;
            state->enemy.aiTimer--;
        }
        if (state->common.minZ > state->common.z) {
            speed = 2000;
            state->enemy.direction = 0x400;
        }
        MOVE_ENEMY(state, speed);
        break;
    }
    if (state->common.z > state->common.maxZ) {
        state->common.z = state->common.maxZ;
    }
}

#define USE_COURSE_PROPS(course)                                                                                       \
    {                                                                                                                  \
        g_HighwayPropData = g_HighwayCourses[course].propData;                                                         \
        g_HighwayPropScripts[0] = g_HighwayCourses[course].propScripts[0];                                             \
        g_HighwayPropScripts[1] = g_HighwayCourses[course].propScripts[1];                                             \
        g_HighwayPropScripts[2] = g_HighwayCourses[course].propScripts[2];                                             \
        g_HighwayPropScripts[3] = g_HighwayCourses[course].propScripts[3];                                             \
        g_HighwayPropScripts[4] = g_HighwayCourses[course].propScripts[4];                                             \
        g_HighwayPropScripts[5] = g_HighwayCourses[course].propScripts[5];                                             \
        g_HighwayPropScripts[6] = g_HighwayCourses[course].propScripts[6];                                             \
        g_HighwayPropScripts[7] = g_HighwayCourses[course].propScripts[7];                                             \
        g_HighwayPropScripts[8] = g_HighwayCourses[course].propScripts[8];                                             \
        g_HighwayPropScripts[9] = g_HighwayCourses[course].propScripts[9];                                             \
    }

void HighwayPropsInit(void) {
    s32 offset;
    s32 i;

    if (!g_HighwayArcadeMode) {
        USE_COURSE_PROPS(0);
    } else {
        USE_COURSE_PROPS(1);
    }
    g_HighwayPropPatternCount = *g_HighwayPropData;
    offset = g_HighwayPropPatternCount + 1;
    for (i = 0; i < g_HighwayPropPatternCount; i++) {
        if (g_HighwayArcadeMode == 0) {
            g_HighwayPropPatterns[i] =
                g_HighwayCourses[0].propData + g_HighwayPropData[offset] + (g_HighwayPropData[offset + 1] << 8);
        }
        if (g_HighwayArcadeMode == 1) {
            g_HighwayPropPatterns[i] =
                g_HighwayCourses[1].propData + g_HighwayPropData[offset] + (g_HighwayPropData[offset + 1] << 8);
        }
        offset += 2;
    }
    for (i = 0; i < LEN(g_HighwayPropRecord); i++) {
        g_HighwayPropRecord[i] = 0;
        g_HighwayPropNeedNext[i] = 1;
    }
}

void HighwayPropScriptStep(u8 index, u8* modelId, s16* offset, s16* height, u16* flags, u16* yaw) {
    u8 patternModel;
    u8 second;
    u8 third;
    HighwayPropScript* rec;

    if (g_HighwayPropNeedNext[index]) {
        rec = &g_HighwayPropScripts[index][g_HighwayPropRecord[index]];
        g_HighwayPropCurrent = rec;
        g_HighwayPropRecord[index]++;
        g_HighwayPropPattern[index] = rec->pattern;
        g_HighwayPropRepeat[index] = rec->repeat;
        g_HighwayPropOffset[index] = rec->offset;
        g_HighwayPropHeight[index] = rec->height;
        g_HighwayPropFlags[index] = rec->flags;
        g_HighwayPropYaw[index] = rec->yaw;
        g_HighwayPropPatternLen[index] = g_HighwayPropData[rec->pattern + 1];
        g_HighwayPropPatternPos[index] = 0;
        g_HighwayPropNeedNext[index] = 0;
    }
    HighwayPropPatternGet(g_HighwayPropPattern[index], g_HighwayPropPatternPos[index], &patternModel, &second,
                          &third);
    g_HighwayPropPatternPos[index]++;
    if (g_HighwayPropPatternPos[index] == g_HighwayPropPatternLen[index]) {
        g_HighwayPropPatternPos[index] = 0;
        if (!--g_HighwayPropRepeat[index]) {
            g_HighwayPropNeedNext[index] = 1;
        }
    }
    *modelId = patternModel;
    *offset = g_HighwayPropOffset[index];
    *height = g_HighwayPropHeight[index];
    *flags = g_HighwayPropFlags[index];
    *yaw = g_HighwayPropYaw[index];
}

// An entry of a pattern has three bytes. The second is read but not used, the third is not even read.
void HighwayPropPatternGet(u8 pattern, u8 index, u8* modelId, u8* second, u8* third) {
    u8* entry;

    entry = &g_HighwayPropPatterns[pattern][index * 3];
    *modelId = entry[0];
    *second = entry[1];
}

void HighwayCameraInit(void) {
    g_HighwayCameraMode = HIGHWAY_CAMERA_FOLLOW;
    g_HighwayCameraEye.vx = 0;
    g_HighwayCameraEye.vy = 0;
    g_HighwayCameraEye.vz = -2000;
    g_HighwayCameraTarget.vx = 0;
    g_HighwayCameraTarget.vy = 0;
    g_HighwayCameraTarget.vz = 0;
    g_HighwayCameraTargetOffset.vx = 0;
    g_HighwayCameraTargetOffset.vy = 0;
    g_HighwayCameraTargetOffset.vz = 0;
    g_HighwayCameraEyeOffset.vx = 0;
    g_HighwayCameraEyeOffset.vy = 0;
    g_HighwayCameraEyeOffset.vz = -500;
    g_HighwayCameraLift = 0;
    g_HighwayCameraFixedPos = 0;
    g_HighwayCameraFixedOffset.vx = 0;
    g_HighwayCameraFixedOffset.vy = 0;
    g_HighwayCameraFixedOffset.vz = 0;
    g_HighwayPathLengthsCopy = g_HighwayPathLengths;
    g_HighwayPathOffsetsCopy = g_HighwayPathOffsets;
}

// Where the sound of a rider comes from, seen from the camera, and how much quieter the distance makes it. Uses the
// variables of HighwayCameraUpdate.
#define GET_PAN_AND_DAMPING(rider)                                                                                     \
    {                                                                                                                  \
        VectorNormal(&delta[rider], &norm[rider]);                                                                     \
        pan = g_HighwayCameraYaw + (0x400 - ratan2(norm[rider].vz, norm[rider].vx));                                   \
        if (pan > 0x800) {                                                                                             \
            pan -= 0x1000;                                                                                             \
        }                                                                                                              \
        if (pan < -0x800) {                                                                                            \
            pan += 0x1000;                                                                                             \
        }                                                                                                              \
        pan >>= 2;                                                                                                     \
        pan += 0x40;                                                                                                   \
        if (pan >= 0x80) {                                                                                             \
            pan = 0x7F;                                                                                                \
        }                                                                                                              \
        if (pan < 0) {                                                                                                 \
            pan = 0;                                                                                                   \
        }                                                                                                              \
        if (vol[rider] > 90) {                                                                                         \
            vol[rider] = 90;                                                                                           \
        }                                                                                                              \
        if (vol[rider] < 0) {                                                                                          \
            vol[rider] = 0;                                                                                            \
        }                                                                                                              \
    }

void HighwayCameraUpdate(s32 trackPos) {
    // Unused locals account for the original stack frame. Their types do not survive in the code.
    MATRIX unused0;
    SVECTOR unused1; // the original reserves this space
    VECTOR d;
    VECTOR n;
    VECTOR pos; // Not used: JetCameraUpdate has the same three locals and samples the track into this one.
    SVECTOR rot;
    SVECTOR outRot;
    SVECTOR near;
    SVECTOR far;
    // Unused locals account for the original stack frame. Their types do not survive in the code.
    VECTOR unused2;
    VECTOR delta[6];
    VECTOR norm[6];
    s32 dist[6];
    s32 vol[6];
    s32 pan;
    s32 lift;
    s32 offset;
    s32 i;
    JetNode* node;
    HighwayRiderState* state;

    delta[0].vx = g_HighwayRiders->nodes[0]->m.t[0] - g_HighwayCameraEye.vx;
    delta[0].vy = g_HighwayRiders->nodes[0]->m.t[1] - g_HighwayCameraEye.vy;
    delta[0].vz = g_HighwayRiders->nodes[0]->m.t[2] - g_HighwayCameraEye.vz;
    dist[0] = SquareRoot0(delta[0].vx * delta[0].vx + delta[0].vy * delta[0].vy + delta[0].vz * delta[0].vz);
    vol[0] = dist[0] >> 5;
    GET_PAN_AND_DAMPING(0);
    g_HighwayEngineVolumeCopy = g_HighwayEngineVolume = AKAO_VOL_MAX - vol[0];
    HighwaySetSlotPan(pan, HIGHWAY_SFX_ACTION);
    HighwaySetSlotPan(pan, HIGHWAY_SFX_PLAYER_ENGINE);
    HighwaySetSlotVolume(g_HighwayEngineVolume, HIGHWAY_SFX_CRASH);
    HighwaySetSlotVolume(g_HighwayEngineVolume, HIGHWAY_SFX_PLAYER_ENGINE);
    g_HighwayNearestEnemyDist = 0x7FFFFFFF;
    g_HighwayNearestEnemy = 0;
    g_HighwayNearestRiderDist = dist[0];
    for (i = 1; i < 6; i++) {
        node = g_HighwayRiders[i].nodes[0];
        delta[i].vx = node->m.t[0] - g_HighwayCameraEye.vx;
        delta[i].vy = node->m.t[1] - g_HighwayCameraEye.vy;
        delta[i].vz = node->m.t[2] - g_HighwayCameraEye.vz;
        state = &g_HighwayRiders[i].state;
        dist[i] = SquareRoot0(delta[i].vx * delta[i].vx + delta[i].vy * delta[i].vy + delta[i].vz * delta[i].vz);
        vol[i] = dist[i] >> 5;
        if (dist[i] < g_HighwayNearestRiderDist && i > 0 && state->common.status != HIGHWAY_RIDER_INACTIVE) {
            g_HighwayNearestRiderDist = dist[i];
        }
        if (dist[i] < g_HighwayNearestEnemyDist && i >= 2 && state->common.status != HIGHWAY_RIDER_INACTIVE) {
            g_HighwayNearestEnemy = i;
            g_HighwayNearestEnemyDist = dist[i];
        }
    }
    if (g_HighwayNearestEnemy) {
        GET_PAN_AND_DAMPING(g_HighwayNearestEnemy);
        g_HighwayEnemyEngineVolume = AKAO_VOL_MAX - vol[g_HighwayNearestEnemy];
        HighwaySetSlotPan(pan, HIGHWAY_SFX_ENEMY_ENGINE);
        HighwaySetSlotVolume(g_HighwayEnemyEngineVolume, HIGHWAY_SFX_ENEMY_ENGINE);
    } else {
        HighwaySetSlotVolume(0, HIGHWAY_SFX_ENEMY_ENGINE);
    }
    g_HighwayCameraLift = 0;
    if (g_HighwayNearestRiderDist < 800) {
        g_HighwayCameraLift = (800 - g_HighwayNearestRiderDist) >> 2;
    }
    lift = (g_HighwayRiders->state.common.z - 350000) >> 11;
    if (lift < 0) {
        lift = 0;
    }
    if (g_HighwayCameraLift < lift) {
        g_HighwayCameraLift = lift;
    }
    switch (g_HighwayCameraMode) {
    case HIGHWAY_CAMERA_FOLLOW:
        near.vx = -(g_HighwayRiders->state.common.x >> 9) * 4 / 3;
        near.vy = 0x55;
        near.vz = g_HighwayRiders->state.common.z >> 9;
        far.vx = g_HighwayRiders->state.common.x >> 8;
        far.vy = 0x78;
        far.vz = g_HighwayRiders->state.common.z >> 8;
        HighwayTrackSample(trackPos + near.vz, near.vx, &g_HighwayCameraEye, &outRot);
        HighwayTrackSamplePos(trackPos + far.vz, far.vx, &g_HighwayCameraTarget);
        g_HighwayLeftWallOtBias = 150;
        g_HighwayRightWallOtBias = 150;
        g_HighwayOtOffset = 0;
        g_HighwayCameraEye.vy -= near.vy;
        offset = g_HighwayCameraTarget.vy - far.vy;
        g_HighwayCameraTarget.vy = lift * 2 + offset;
        break;
    case HIGHWAY_CAMERA_PATH:
        HighwayPathSample(g_HighwayCameraPathPos, g_HighwayCameraPath, &g_HighwayCameraOffset, 1);
        near.vy = 0x55;
        far.vy = 0x78;
        far.vx = g_HighwayRiders->state.common.x >> 8;
        far.vz = g_HighwayRiders->state.common.z >> 8;
        near.vz = (g_HighwayRiders->state.common.z >> 9) + g_HighwayCameraOffset.vz;
        near.vx = -(g_HighwayRiders->state.common.x >> 9) * 4 / 3 + g_HighwayCameraOffset.vx;
        HighwayTrackSample(trackPos + near.vz, near.vx, &g_HighwayCameraEye, &outRot);
        HighwayTrackSamplePos(trackPos + far.vz, far.vx, &g_HighwayCameraTarget);
        g_HighwayLeftWallOtBias = 200;
        g_HighwayRightWallOtBias = 200;
        g_HighwayCameraEye.vy -= near.vy;
        g_HighwayCameraEye.vy -= g_HighwayCameraOffset.vy;
        g_HighwayCameraTarget.vy -= far.vy;
        g_HighwayCameraTarget.vy += lift * 2;
        if (g_HighwayCameraOffset.vx > 350) {
            g_HighwayRightWallOtBias = 40;
        }
        if (g_HighwayCameraOffset.vx < -350) {
            g_HighwayLeftWallOtBias = 40;
        }
        g_HighwayCameraPathPos += g_HighwayCameraPathStep;
        if (g_HighwayCameraPathPos > g_HighwayCameraPathEnd) {
            g_HighwayCameraMode = HIGHWAY_CAMERA_FOLLOW;
        }
        if (g_HighwayArcadeMode == 1) {
            if (g_HighwayCameraEye.vy >= -2899 && g_HighwayBanner == HIGHWAY_BANNER_FINISH) {
                g_HighwayOtOffset = 300;
            } else {
                g_HighwayOtOffset = 0;
            }
        }
        break;
    case HIGHWAY_CAMERA_FIXED:
        HighwayTrackSample(g_HighwayCameraFixedPos, g_HighwayCameraFixedOffset.vx + g_HighwayCameraEyeOffset.vx,
                           &g_HighwayCameraEye, &outRot);
        HighwayTrackSamplePos(trackPos + (g_HighwayRiders->state.common.z >> 8), g_HighwayRiders->state.common.x >> 8,
                              &g_HighwayCameraTarget);
        g_HighwayLeftWallOtBias = 200;
        g_HighwayRightWallOtBias = 200;
        g_HighwayCameraEye.vy -= g_HighwayCameraFixedOffset.vy;
        g_HighwayCameraOffset.vx = g_HighwayCameraEyeOffset.vx;
        g_HighwayCameraOffset.vy = g_HighwayCameraEyeOffset.vy;
        g_HighwayCameraOffset.vz = g_HighwayCameraEyeOffset.vz;
        if (g_HighwayCameraEyeOffset.vx > 350) {
            g_HighwayRightWallOtBias = 40;
        }
        if (g_HighwayCameraEyeOffset.vx < -350) {
            g_HighwayLeftWallOtBias = 40;
        }
        break;
    case HIGHWAY_CAMERA_OFFSET:
        HighwayTrackSample(
            trackPos + g_HighwayCameraEyeOffset.vz, g_HighwayCameraEyeOffset.vx, &g_HighwayCameraEye, &outRot);
        HighwayTrackSamplePos(trackPos + g_HighwayCameraTargetOffset.vz + (g_HighwayRiders->state.common.z >> 8),
                              g_HighwayCameraTargetOffset.vx, &g_HighwayCameraTarget);
        g_HighwayLeftWallOtBias = 200;
        g_HighwayRightWallOtBias = 200;
        g_HighwayCameraTarget.vy += g_HighwayCameraTargetOffset.vy;
        g_HighwayCameraEye.vy += g_HighwayCameraEyeOffset.vy;
        g_HighwayCameraOffset.vx = g_HighwayCameraEyeOffset.vx;
        g_HighwayCameraOffset.vy = g_HighwayCameraEyeOffset.vy;
        g_HighwayCameraOffset.vz = g_HighwayCameraEyeOffset.vz;
        if (g_HighwayCameraEyeOffset.vx > 350) {
            g_HighwayRightWallOtBias = 40;
        }
        if (g_HighwayCameraEyeOffset.vx < -350) {
            g_HighwayLeftWallOtBias = 40;
        }
        break;
    }
    d.vx = g_HighwayCameraTarget.vx - g_HighwayCameraEye.vx;
    d.vy = g_HighwayCameraTarget.vy - (g_HighwayCameraEye.vy - g_HighwayCameraLift);
    d.vz = g_HighwayCameraTarget.vz - g_HighwayCameraEye.vz;
    g_HighwayCameraPos.vx = g_HighwayCameraTarget.vx;
    g_HighwayCameraPos.vy = g_HighwayCameraTarget.vy - (g_HighwayCameraLift >> 1);
    g_HighwayCameraPos.vz = g_HighwayCameraTarget.vz;
    if (SquareRoot0(d.vx * d.vx + d.vy * d.vy + d.vz * d.vz) > 0x1000) {
        VectorNormal(&d, &n);
        rot.vx = ratan2(n.vy, SquareRoot0(n.vx * n.vx + n.vz * n.vz));
        rot.vy = ratan2(n.vz, n.vx) - 0x400;
        rot.vz = 0;
    } else {
        rot.vx = ratan2(d.vy, SquareRoot0(d.vx * d.vx + d.vz * d.vz));
        rot.vy = ratan2(d.vz, d.vx) - 0x400;
        rot.vz = 0;
    }
    g_HighwayCameraMatrices->translation.t[0] = d.vx;
    g_HighwayCameraMatrices->translation.t[1] = d.vy;
    g_HighwayCameraMatrices->translation.t[2] = d.vz;
    g_HighwayCameraMatrices->rollAngle.vz = -outRot.vz;
    g_HighwayCameraRolled = g_HighwayCameraMatrices->rollAngle.vz != 0;
    RotMatrix(&g_HighwayCameraMatrices->rollAngle, &g_HighwayCameraMatrices->roll);
    RotMatrix(&rot, &g_HighwayCameraMatrices->rotation);
    CompMatrix(
        &g_HighwayCameraMatrices->rotation, &g_HighwayCameraMatrices->translation, &g_HighwayCameraMatrices->view);
    CompMatrix(
        &g_HighwayCameraMatrices->rotation, &g_HighwayCameraMatrices->translation, &g_HighwayCameraMatrices->levelView);
    CompMatrix(&g_HighwayCameraMatrices->roll, &g_HighwayCameraMatrices->view, &g_HighwayCameraMatrices->view);
    g_HighwayCameraYaw = rot.vy;
}

void HighwayCameraHook(void) {}

void HighwayCameraSetPath(s32 pathIndex, u8 mode, s32 step) {
    g_HighwayCameraMode = mode;
    HighwayPathLoad(pathIndex);
    g_HighwayCameraPathPos = 0;
    g_HighwayCameraPathStep = step;
    g_HighwayCameraPath = g_HighwayPath;
    g_HighwayCameraPathEnd = ((g_HighwayPathLen - 1) << 16) - 1;
}

// Load path pathIndex: like the path part of JetObjectPathLoad.
void HighwayPathLoad(u8 pathIndex) {
    s32* lengths;
    s32* offsets;
    s32 offset;

    lengths = g_HighwayPathLengths;
    offsets = g_HighwayPathOffsets;
    g_HighwayPathLen = lengths[pathIndex];
    offset = offsets[pathIndex];
    g_HighwayPath = (SVECTOR*)(g_HighwayPathData + offset);
}

// Sample a path at a 16.16 position, like JetPathSample, but with x mirrored.
void HighwayPathSample(u32 pathPosition, SVECTOR* path, VECTOR* position, u8 keepYZ) {
    SVECTOR seg[2];
    VECTOR delta;
    s32 idx;
    s32 dx;
    s32 dy;
    s32 dz;
    s32 frac;

    idx = pathPosition >> 16;
    frac = pathPosition & 0xFFFF;
    seg[0].vx = path[idx].vx;
    seg[0].vy = path[idx].vy;
    seg[0].vz = path[idx].vz;
    seg[1].vx = path[idx + 1].vx;
    seg[1].vy = path[idx + 1].vy;
    seg[1].vz = path[idx + 1].vz;
    dx = seg[1].vx - seg[0].vx;
    dy = seg[1].vy - seg[0].vy;
    dz = seg[1].vz - seg[0].vz;
    delta.vx = dx;
    delta.vy = dy;
    delta.vz = dz;
    delta.vx = frac * dx;
    delta.vy = frac * dy;
    delta.vz = frac * dz;
    delta.vx = delta.vx >> 16;
    delta.vy = delta.vy >> 16;
    delta.vz = delta.vz >> 16;
    if (!keepYZ) {
        position->vx = -path[idx].vx - delta.vx;
        position->vy = -path[idx].vy - delta.vy;
        position->vz = -path[idx].vz - delta.vz;
    } else {
        position->vx = -path[idx].vx - delta.vx;
        position->vy = path[idx].vy + delta.vy;
        position->vz = path[idx].vz + delta.vz;
    }
}

void HighwayInputReset(void) {
    g_HighwayPadReset = 0;
    g_HighwayPadDir = 0;
    g_HighwayPadAction = HIGHWAY_PAD_NONE;
    g_HighwayInputDisabled = 0;
}

static inline s32 HighwayReadPad(void) {
    if (!g_HighwayInputDisabled) {
        // The minigames still pass the pad number to the no-argument reader.
        g_HighwayPadKeys = ((u32 (*)())InputReadPadsRaw)(1);
        return 0;
    }
    g_HighwayPadKeys = 0;
    return 0;
}

void HighwayInputUpdate(void) {
    // Unused locals account for the original stack frame. Their types do not survive in the code.
    VECTOR unused;

    if (!HighwayReadPad()) {
        g_HighwayPadDir = 0;
        g_HighwayPadAction = HIGHWAY_PAD_NONE;
        if (g_HighwayPadKeys & PAD_LEFT) {
            g_HighwayPadDir = 4;
        }
        if (g_HighwayPadKeys & PAD_RIGHT) {
            g_HighwayPadDir = 6;
        }
        if (g_HighwayPadKeys & PAD_UP) {
            g_HighwayPadDir = 8;
            if (g_HighwayPadKeys & PAD_LEFT) {
                g_HighwayPadDir = 7;
            }
            if (g_HighwayPadKeys & PAD_RIGHT) {
                g_HighwayPadDir = 9;
            }
        }
        if (g_HighwayPadKeys & PAD_DOWN) {
            g_HighwayPadDir = 2;
            if (g_HighwayPadKeys & PAD_LEFT) {
                g_HighwayPadDir = 1;
            }
            if (g_HighwayPadKeys & PAD_RIGHT) {
                g_HighwayPadDir = 3;
            }
        }
        if (g_HighwayPadKeys & PAD_SQUARE) {
            g_HighwayPadAction = HIGHWAY_PAD_ATTACK_LEFT;
        }
        if (g_HighwayPadKeys & PAD_CIRCLE) {
            g_HighwayPadAction = HIGHWAY_PAD_ATTACK_RIGHT;
        }
    }
}
