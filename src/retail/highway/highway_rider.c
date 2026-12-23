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
    g_HighwayEffectModels[0] = 0x8E;
    g_HighwayEffectModels[1] = 0x95;
    g_HighwayEffectModels[2] = 0x94;
    g_HighwayEnemyCount = 0;
    g_HighwayEffectModels[3] = 0xB1;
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

// Clear rider record index; state 5 marks it inactive.
inline void HighwayRiderReset(s32 index) {
    HighwayRiderState* state;
    s32 i;

    state = &g_HighwayRiders[index].state;
    g_HighwayRiders[index].reserved0 = 0;
    g_HighwayRiders[index].reserved4 = 0;
    g_HighwayRiders[index].reserved8 = 0;
    g_HighwayRiders[index].rotation.vx = 0;
    g_HighwayRiders[index].rotation.vy = 0;
    g_HighwayRiders[index].rotation.vz = 0;
    for (i = LEN(state->raw) - 1; i >= 0; i--) {
        state->raw[i] = 0;
    }
    state->common.status = 5;
}

// These two initializers address the state as words. Direct structure stores
// change the instruction schedule, so derive the indices from the field layout.
#define RIDER_PARAM(words, field) (words)[(u32)&((HighwayRiderParams*)0)->field / sizeof(s32)]

void HighwayRidersSetup(void) {
    s32* params;

    HighwayRiderReset(0);
    params = g_HighwayRiders[0].state.raw;
    RIDER_PARAM(params, status) = 0;
    RIDER_PARAM(params, type) = 0;
    RIDER_PARAM(params, allocatedNodes) = 4;
    RIDER_PARAM(params, nodeCount) = 2;
    RIDER_PARAM(params, modelIndex) = 1;
    RIDER_PARAM(params, secondModelIndex) = 0;
    RIDER_PARAM(params, x) = 0;
    RIDER_PARAM(params, z) = 0x3E800;
    RIDER_PARAM(params, maxZ) = 0xDAC00;
    RIDER_PARAM(params, minZ) = 0x1F400;
    RIDER_PARAM(params, nodeOtBias[0]) = 0;
    RIDER_PARAM(params, nodeOtBias[1]) = 70;
    RIDER_PARAM(params, nodeOtBias[2]) = 70;
    RIDER_PARAM(params, nodeOtBias[3]) = 70;
    RIDER_PARAM(params, frontZ) = 20;
    RIDER_PARAM(params, rearZ) = 100;
    RIDER_PARAM(params, frontRadius) = 36;
    RIDER_PARAM(params, rearRadius) = 36;
    RIDER_PARAM(params, acceleration) = 48;
    RIDER_PARAM(params, speedThreshold) = 48;
    RIDER_PARAM(params, enabled) = 1;
    g_HighwayRiders[0].nodes[0] = HighwayNodeAlloc(0x61, 0, 0, 1, &g_HighwayRootNode, 0, 0, 0, 0, 0, 0);
    g_HighwayRiders[0].nodes[1] = HighwayNodeAlloc(0x9B, 0, 0, 1, g_HighwayRiders[0].nodes[0], 0, -10, 85, 0, 0, 0);
    g_HighwayRiders[0].nodes[2] = HighwayNodeAlloc(0x95, 0, 0, 1, g_HighwayRiders[0].nodes[0], -80, 0, -40, 0, 0, 0);
    g_HighwayRiders[0].nodes[3] = HighwayNodeAlloc(0x61, 0, 0, 1, g_HighwayRiders[0].nodes[0], 0, 0, 0, 0, 0, 0);

    HighwayRiderReset(1);
    params = g_HighwayRiders[1].state.raw;
    RIDER_PARAM(params, status) = 0;
    RIDER_PARAM(params, type) = 1;
    RIDER_PARAM(params, allocatedNodes) = 3;
    RIDER_PARAM(params, nodeCount) = 3;
    if (!g_HighwayArcadeMode) {
        RIDER_PARAM(params, modelIndex) = 2;
        RIDER_PARAM(params, secondModelIndex) = 13;
    } else {
        RIDER_PARAM(params, modelIndex) = 17;
        RIDER_PARAM(params, secondModelIndex) = 19;
    }
    RIDER_PARAM(params, x) = 0;
    RIDER_PARAM(params, z) = 0x9C400;
    RIDER_PARAM(params, maxZ) = 0x9C400;
    RIDER_PARAM(params, minZ) = 0x5DC00;
    RIDER_PARAM(params, nodeOtBias[0]) = 0;
    RIDER_PARAM(params, nodeOtBias[1]) = 70;
    RIDER_PARAM(params, nodeOtBias[2]) = 75;
    RIDER_PARAM(params, enabled) = 1;
    RIDER_PARAM(params, steerChance) = 0x800;
    RIDER_PARAM(params, acceleration) = 500;
    RIDER_PARAM(params, frontZ) = -30;
    RIDER_PARAM(params, rearZ) = 100;
    RIDER_PARAM(params, frontRadius) = 75;
    RIDER_PARAM(params, rearRadius) = 75;
    g_HighwayRiders[1].nodes[0] = HighwayNodeAlloc(0x61, 0, 0, 1, &g_HighwayRootNode, 0, 0, 0, 0, 0, 0);
    g_HighwayRiders[1].nodes[1] = HighwayNodeAlloc(0x99, 0, 0, 1, g_HighwayRiders[1].nodes[0], 0, 0, 0, 0, 0, 0);
    g_HighwayRiders[1].nodes[2] = HighwayNodeAlloc(0x9A, 0, 0, 1, g_HighwayRiders[1].nodes[0], 0, 3, -6, 0, 0, 0);

    HighwayRiderReset(5);
    params = g_HighwayRiders[5].state.raw;
    RIDER_PARAM(params, status) = 5;
    RIDER_PARAM(params, type) = 10;
    RIDER_PARAM(params, allocatedNodes) = 2;
    RIDER_PARAM(params, nodeCount) = 1;
    RIDER_PARAM(params, modelIndex) = 12;
    RIDER_PARAM(params, secondModelIndex) = 19;
    RIDER_PARAM(params, x) = 0x3E800;
    RIDER_PARAM(params, z) = -7000;
    RIDER_PARAM(params, maxZ) = 0x5DC00;
    RIDER_PARAM(params, minZ) = 0x1F400;
    RIDER_PARAM(params, nodeOtBias[0]) = 0;
    RIDER_PARAM(params, nodeOtBias[1]) = 70;
    RIDER_PARAM(params, nodeOtBias[2]) = 70;
    RIDER_PARAM(params, frontZ) = -80;
    RIDER_PARAM(params, rearZ) = 75;
    RIDER_PARAM(params, frontRadius) = 132;
    RIDER_PARAM(params, rearRadius) = 240;
    RIDER_PARAM(params, steerChance) = 0x100;
    RIDER_PARAM(params, speedThreshold) = 0x1000;
    RIDER_PARAM(params, acceleration) = 250;
    RIDER_PARAM(params, randomLimit) = 30;
    RIDER_PARAM(params, hp) = 9999;
    RIDER_PARAM(params, maxHp) = 9999;
    RIDER_PARAM(params, enabled) = 1;
    g_HighwayRiders[5].nodes[0] = HighwayNodeAlloc(0x61, 0, 0, 1, &g_HighwayRootNode, 0, 0, 0, 0, 0, 0);
    g_HighwayRiders[5].nodes[1] = HighwayNodeAlloc(0x61, 0, 0, 1, g_HighwayRiders[5].nodes[0], 0, 0, 0, 0, 0, 0);
}

void HighwayEnemyInit(s32 index) {
    s32* params;

    params = g_HighwayRiders[index].state.raw;
    RIDER_PARAM(params, type) = 2;
    RIDER_PARAM(params, maxZ) = 0xBB800;
    RIDER_PARAM(params, minZ) = 0x1F400;
    RIDER_PARAM(params, allocatedNodes) = 3;
    g_HighwayEnemyCount++;
    RIDER_PARAM(params, nodeOtBias[1]) = 70;
    RIDER_PARAM(params, nodeCount) = 2;
    RIDER_PARAM(params, nodeOtBias[2]) = 70;
    RIDER_PARAM(params, nodeOtBias[0]) = 0;
    RIDER_PARAM(params, enabled) = 1;
    RIDER_PARAM(params, frontZ) = 20;
    RIDER_PARAM(params, rearZ) = 100;
    RIDER_PARAM(params, frontRadius) = 36;
    RIDER_PARAM(params, rearRadius) = 36;
    RIDER_PARAM(params, steerChance) = 0x400;
    RIDER_PARAM(params, speedThreshold) = 0x400;
    RIDER_PARAM(params, acceleration) = 450;
    RIDER_PARAM(params, randomLimit) = 20;
    RIDER_PARAM(params, status) = 5;
    g_HighwayRiders[index].nodes[0] = HighwayNodeAlloc(0x61, 0, 0, 1, &g_HighwayRootNode, 0, 0, 0, 0, 0, 0);
    g_HighwayRiders[index].nodes[1] =
        HighwayNodeAlloc(0x9B, 0, 0, 1, g_HighwayRiders[index].nodes[0], 0, 0, 120, 0, 0, 0);
    g_HighwayRiders[index].nodes[2] =
        HighwayNodeAlloc(0x94, 0, 0, 1, g_HighwayRiders[index].nodes[0], 0, 0, 0, 0, 0, 0);
    switch (index) {
    case 2:
        RIDER_PARAM(params, x) = -0xC800;
        RIDER_PARAM(params, z) = -0xBB800;
        break;
    case 3:
        RIDER_PARAM(params, x) = 0;
        RIDER_PARAM(params, z) = -0xBB800;
        break;
    case 4:
        RIDER_PARAM(params, x) = 0xC800;
        RIDER_PARAM(params, z) = -0xBB800;
        break;
    }
}

#undef RIDER_PARAM

void HighwayRiderClampHook(void) {}

void HighwayRidersClamp(void) {
    HighwayRiderClamp(0);
    HighwayRiderClamp(1);
    if (g_HighwayRiders[2].state.common.status != 5) {
        HighwayRiderClamp(2);
    }
    if (g_HighwayRiders[3].state.common.status != 5) {
        HighwayRiderClamp(3);
    }
    if (g_HighwayRiders[4].state.common.status != 5) {
        HighwayRiderClamp(4);
    }
    if (g_HighwayRiders[5].state.common.status != 5) {
        HighwayRiderClamp(5);
    }
}

void HighwayRiderClamp(s32 index) {
    // Unused locals account for the original stack frame. Their types do not survive in the code.
    VECTOR unused[2];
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
        if (rand() % 60 == 0 && g_HighwayRiders[2].state.common.status == 5) {
            HighwayEnemySpawn(2);
        }
        if (rand() % 60 == 0 && g_HighwayRiders[3].state.common.status == 5) {
            HighwayEnemySpawn(3);
        }
        if (rand() % 60 == 0 && g_HighwayRiders[4].state.common.status == 5) {
            HighwayEnemySpawn(4);
        }
    }
    if (g_HighwayEnemySpawnDelay) {
        g_HighwayEnemySpawnDelay--;
    }
}

void HighwayEnemySpawn(s32 index) {
    HighwayRiderState* reset;
    HighwayRiderState* state;
    s32 i;
    s32 r;
    s32 modelIndex;

    reset = &g_HighwayRiders[index].state;
    g_HighwayRiders[index].reserved0 = 0;
    g_HighwayRiders[index].reserved4 = 0;
    g_HighwayRiders[index].reserved8 = 0;
    g_HighwayRiders[index].rotation.vx = 0;
    g_HighwayRiders[index].rotation.vy = 0;
    g_HighwayRiders[index].rotation.vz = 0;
    for (i = LEN(reset->raw) - 1; i >= 0; i--) {
        reset->raw[i] = 0;
    }
    reset->common.status = 5;
    HighwayEnemyInit(index);
    state = &g_HighwayRiders[index].state;
    r = rand() % 3;
    switch (r) {
    case 0:
        state->common.hp = 5;
        state->common.maxHp = 5;
        modelIndex = index + 1;
        break;
    case 1:
        modelIndex = index + 7;
        state->common.hp = 60;
        state->common.maxHp = 60;
        break;
    case 2:
        modelIndex = index + 12;
        state->common.hp = 30;
        state->common.maxHp = 30;
        break;
    default:
        modelIndex = index + 1;
        state->common.hp = 40;
        state->common.maxHp = 40;
        break;
    }
    state = &g_HighwayRiders[index].state;
    state->common.secondModelIndex = index + 4;
    state->common.status = 0;
    state->common.modelIndex = modelIndex;
    state->common.aiMode = r + 10;
}

void HighwayDeactivateRider(s32 index) {
    HighwayRiderState* state;
    s32 i;

    state = &g_HighwayRiders[index].state;
    g_HighwayKawaiModels[state->common.modelIndex].flags = 0;
    g_HighwayKawaiModels[state->common.secondModelIndex].flags = 0;
    state->common.status = 5;
    for (i = 0; i < state->common.allocatedNodes; i++) {
        HighwayNodeFree(g_HighwayRiders[index].nodes[i]);
    }
}

void HighwayRidersMove(void) {
    if (g_HighwayRiders[0].state.common.status != 5) {
        HighwayRiderMove(0);
    }
    if (g_HighwayRiders[1].state.common.status != 5) {
        HighwayRiderMove(1);
    }
    if (g_HighwayRiders[5].state.common.status != 5) {
        HighwayRiderMove(5);
    }
    if (g_HighwayRiders[2].state.common.status != 5) {
        HighwayEnemyMove(2);
    }
    if (g_HighwayRiders[3].state.common.status != 5) {
        HighwayEnemyMove(3);
    }
    if (g_HighwayRiders[4].state.common.status != 5) {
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
    case 0:
        if (!state->common.onPath) {
            if (!state->common.attackTimer) {
                if (g_HighwayPadAction == 1) {
                    state->common.attackTimer = 29;
                }
                if (g_HighwayPadAction == 2) {
                    state->common.attackTimer = -29;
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
            if (state->common.status == 6) {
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
                if (state->common.lean >= 0x400) {
                    state->common.lean -= 0xC00;
                }
                if (state->common.lean < -0x3FF) {
                    state->common.lean += 0xC00;
                }
                if (state->common.lean > -0x400 && state->common.lean < 0x400) {
                    state->common.lean = 0;
                }
            } else {
                state->common.lean += rcos(angle) >> 1;
                if (state->common.lean > 0x4400) {
                    state->common.lean = 0x4400;
                }
                if (state->common.lean < -0x4400) {
                    state->common.lean = -0x4400;
                }
                state->common.leanRadius = ABS(state->common.lean >> 9);
            }
        } else {
            HighwayPathSample(state->common.pathPos, state->common.path, &pos, 1);
            HighwayPathSample(state->common.pathPos + 0x80000, state->common.path, &ahead, 1);
            if (state->common.lastPathX < pos.vx) {
                state->common.motionStep += state->common.acceleration * 2;
            }
            if (state->common.lastPathX > pos.vx) {
                state->common.motionStep -= state->common.acceleration * 2;
            }
            if (state->common.motionStep > 0x200) {
                state->common.motionStep = 0x200;
            }
            if (state->common.motionStep < -0x200) {
                state->common.motionStep = -0x200;
            }
            state->common.x = (pos.vx << 7) + state->common.pathOriginX;
            state->common.z = (pos.vz << 7) + state->common.pathOriginZ;
            state->common.lastPathX = pos.vx;
            if ((state->common.pathPos += 0x10000) > state->common.pathEnd) {
                state->common.onPath = 0;
                state->common.status = 0;
                g_HighwayRiders[0].state.common.crashTimer = 0x49;
                g_HighwayRiders[1].state.common.direction = 0x31;
                g_HighwayRiders[0].state.common.nodeCount--;
            }
        }
        break;
    case 1:
        if (!state->common.onPath) {
            if (state->common.direction) {
                state->common.acceleration = 0;
            }
            if (state->common.z > state->common.maxZ) {
                state->common.decisionTimer = 1;
                state->common.targetDirection = 0xC00;
            }
            if (state->common.z < state->common.minZ) {
                state->common.decisionTimer = 1;
                state->common.targetDirection = 0x400;
            }
            if (!state->common.decisionTimer) {
                if (rand() % 4096 < state->common.steerChance) {
                    state->common.decisionTimer = 10;
                    state->common.targetDirection = rand() % 4096;
                    state->common.velX = state->common.velX * 8 / 10;
                    state->common.velZ = state->common.velZ * 8 / 10;
                }
            } else {
                state->common.decisionTimer--;
                state->common.velX += (rcos(state->common.targetDirection) * state->common.acceleration) >> 12;
                state->common.velZ += (rsin(state->common.targetDirection) * state->common.acceleration) >> 11;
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
    case 10:
        if (!state->common.onPath) {
            if (rand() % 30 == 0) {
                if (!state->common.lean) {
                    HighwayPlaySfx(SFX_HIGHWAY_SMACK, 2, 0);
                }
                state->common.lean = 3;
            }
            if (state->common.z > state->common.maxZ) {
                state->common.targetDirection = 1;
                state->common.direction = 0xC00;
            }
            if (state->common.z < state->common.minZ) {
                state->common.targetDirection = 1;
                state->common.direction = 0x400;
            }
            if (!state->common.targetDirection) {
                if (rand() % 4096 < state->common.steerChance) {
                    if (rand() % 4096 < state->common.speedThreshold) {
                        state->common.direction = HighwayRiderAngle(&g_HighwayRiders[index], &g_HighwayRiders[1]);
                    } else {
                        state->common.direction = rand() % 4096;
                    }
                    state->common.targetDirection = rand() % (state->common.randomLimit + 1);
                }
            } else {
                state->common.targetDirection--;
                state->common.velX += (rcos(state->common.direction) * state->common.acceleration) >> 12;
                state->common.velZ += (rsin(state->common.direction) * state->common.acceleration) >> 11;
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
            if (state->common.animationTick) {
                state->common.secondAnimation = 0;
                state->common.overrideSecondAnimation = 1;
                state->common.secondFrame = (state->common.animationTick >> 2) % 11;
            }
        }
        break;
    }
}

void HighwayEnemyMove(s32 index) {
    // Unused locals account for the original stack frame. Their types do not survive in the code.
    MATRIX unused[2];
    SVECTOR unused2;
    HighwayRiderState* state;

    state = &g_HighwayRiders[index].state;
    if (state->common.status != 5) {
        HighwayEnemyAi(index);
        if (state->common.z > state->common.maxZ) {
            state->common.z = state->common.maxZ;
        }
    }
}

void HighwayRidersAction(void) {
    if (g_HighwayRiders[0].state.common.status != 5) {
        HighwayRiderAction(0);
    }
    if (g_HighwayRiders[1].state.common.status != 5) {
        HighwayRiderAction(1);
    }
    if (g_HighwayRiders[2].state.common.status != 5) {
        HighwayRiderAction(2);
    }
    if (g_HighwayRiders[3].state.common.status != 5) {
        HighwayRiderAction(3);
    }
    if (g_HighwayRiders[4].state.common.status != 5) {
        HighwayRiderAction(4);
    }
    if (g_HighwayRiders[5].state.common.status != 5) {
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
    HighwayRiderState* despawn;
    JetNode* node;
    MATRIX* m;
    HighwayObject* object;
    s16 turn;
    s32 frame;
    s32 i;
    s32 j;
    s32 angle;
    u8 hit;
    u8 found;
    u8 inRange;

    state = &g_HighwayRiders[index].state;
    node = g_HighwayRiders[index].nodes[0];
    m = &node->m;
    switch (state->common.type) {
    case 0:
        state->common.overrideAnimation = 0;
        HighwayTrackSample((state->common.z >> 8) + g_HighwayRidersTrackPos, state->common.x >> 8, &pos, &rot);
        if ((g_HighwayPadKeys & 0x2000) && state->common.motionStep < 0x200) {
            state->common.motionStep += state->common.acceleration;
        }
        if ((g_HighwayPadKeys & 0x8000) && state->common.motionStep > -0x200) {
            state->common.motionStep -= state->common.acceleration;
        }
        if (!g_HighwayPadDir) {
            if (state->common.motionStep > state->common.speedThreshold) {
                state->common.motionStep -= state->common.speedThreshold;
            }
            if (-state->common.speedThreshold > state->common.motionStep) {
                state->common.motionStep += state->common.speedThreshold;
            }
            if (-state->common.speedThreshold < state->common.motionStep && state->common.motionStep < state->common.speedThreshold) {
                state->common.motionStep = 0;
            }
        }
        if (state->common.attackTimer) {
            state->common.overrideAnimation = 1;
            if (state->common.attackTimer > 0) {
                state->common.attackTimer--;
                state->common.animation = 2;
                state->common.frame = 29 - state->common.attackTimer;
            }
            if (state->common.attackTimer < 0) {
                state->common.attackTimer++;
                state->common.animation = 3;
                state->common.frame = state->common.attackTimer + 29;
            }
            inRange = state->common.attackTimer >= -22 && state->common.attackTimer <= -11;
            if (state->common.attackTimer >= 11 && state->common.attackTimer <= 19) {
                inRange = 1;
            }
            found = 0;
            if (inRange) {
                hits[2] = 0;
                hits[3] = 0;
                hits[4] = 0;
                HighwaySetSlotVolume(g_HighwayEngineVolume, 2);
                HighwayPlaySfx(5, 2, 14);
                HighwaySetSlotPitch(0, 2);
                for (i = 2; i < 6; i++) {
                    if ((u32)g_HighwayRiders[i].state.common.status < 2 &&
                        HighwayRiderDistance(&g_HighwayRiders[0], &g_HighwayRiders[i]) < 160) {
                        angle = HighwayRiderAngle(&g_HighwayRiders[0], &g_HighwayRiders[i]);
                        hit = 0;
                        if (angle < 0) {
                            angle += 0x1000;
                        }
                        if (state->common.attackTimer < 0) {
                            hit = angle >= 1 && angle <= 0x383;
                            if (angle >= 0xE71 && angle <= 0xFFF) {
                                hit = 1;
                            }
                        }
                        if (state->common.attackTimer > 0 && angle >= 0x47D && angle <= 0x98F) {
                            hit = 1;
                        }
                        if (hit == 1) {
                            hits[i] = 1;
                            found = 1;
                        }
                    }
                }
                if (found == 1) {
                    HighwaySetSlotVolume(g_HighwayEngineVolume, 2);
                    HighwayPlaySfx(0x12, 2, -30);
                    HighwaySetSlotPitch(0, 2);
                    for (i = 2; i < 5; i++) {
                        if (hits[i] == 1) {
                            HighwayRiderDamage(i, 50);
                        }
                    }
                }
            }
        }
        if (!state->common.crashTimer) {
            turn = state->common.motionStep;
            if (rand() % 10 == 0) {
                state->common.decisionTimer = 1;
            }
            if (rand() % 30 == 0) {
                if (!state->common.turnTimer) {
                    HighwayPlaySfx(0x12D, 2, 0);
                }
                state->common.turnTimer = 3;
            }
        } else {
            turn = 0;
            if (state->common.crashTimer >= 2) {
                state->common.crashTimer--;
            }
            state->common.overrideAnimation = 1;
            state->common.animation = 6;
            state->common.overrideSecondAnimation = 1;
            state->common.secondAnimation = 1;
            state->common.frame = 0x49 - state->common.crashTimer;
            state->common.secondFrame = 0x49 - state->common.crashTimer;
        }
        rot.vz += turn;
        if (turn > -50 && turn < 50) {
            turn = 0;
        }
        frame = (turn >> 4) + (state->common.lean >> 10) + 18;
        if (frame < 1) {
            frame = 1;
        } else if (frame > 36) {
            frame = 36;
        }
        if (turn && !state->common.overrideSecondAnimation && !state->common.attackTimer) {
            state->common.overrideAnimation = 1;
            state->common.animation = 1;
            state->common.frame = frame;
        }
        m->t[0] = pos.vx;
        m->t[1] = pos.vy;
        m->t[2] = pos.vz;
        RotMatrixYXZ(&rot, m);
        break;
    case 1:
        HighwayTrackSample((state->common.z >> 8) + g_HighwayRidersTrackPos, state->common.x >> 8, &pos, &rot);
        HighwayTrackSample(
            (state->common.z >> 8) + g_HighwayRidersTrackPos + 4000, state->common.x >> 8, &ahead, &aheadRot);
        if (state->common.status == 1) {
            if (--state->common.hitTimer == -1) {
                state->common.status = 0;
            }
            state->common.secondAnimation = 3;
            state->common.overrideSecondAnimation = 1;
            state->common.secondFrame = 18 - state->common.hitTimer;
        }
        if (state->common.direction >= 2) {
            if (state->common.direction >= 3) {
                state->common.direction--;
            }
            state->common.overrideSecondAnimation = 1;
            state->common.secondAnimation = 2;
            state->common.overrideAnimation = 1;
            state->common.animation = 1;
            state->common.secondFrame = 49 - state->common.direction;
            state->common.frame = 49 - state->common.direction;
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
            state->common.overrideSecondAnimation = 1;
            state->common.secondAnimation = 1;
            state->common.secondFrame = frame;
        }
        rot.vz += -turn >> 1;
        m->t[0] = pos.vx;
        m->t[1] = pos.vy;
        m->t[2] = pos.vz;
        RotMatrixYXZ(&rot, m);
        break;
    case 10:
        HighwayTrackSample((state->common.z >> 8) + g_HighwayRidersTrackPos, state->common.x >> 8, &pos, &rot);
        node->m.t[0] = pos.vx;
        node->m.t[1] = pos.vy;
        node->m.t[2] = pos.vz;
        RotMatrixYXZ(&rot, m);
        break;
    case 2:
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
        if (turn && !state->common.overrideAnimation) {
            state->common.overrideAnimation = 1;
            state->common.animation = 1;
            state->common.frame = frame;
        }
        if (state->common.status == 1) {
            if (--state->common.attackTimer == -1) {
                state->common.status = 0;
            }
            state->common.animation = 2;
            state->common.overrideAnimation = 1;
            state->common.overrideSecondAnimation = 1;
            state->common.secondAnimation = 1;
            state->common.frame = 28 - state->common.attackTimer;
            state->common.secondFrame = 28 - state->common.attackTimer;
        }
        if (state->common.status == 2) {
            if (--state->common.crashTimer == -1) {
                despawn = &g_HighwayRiders[index].state;
                g_HighwayKawaiModels[despawn->common.modelIndex].flags = 0;
                g_HighwayKawaiModels[despawn->common.secondModelIndex].flags = 0;
                despawn->common.status = 5;
                for (j = 0; j < despawn->common.allocatedNodes; j++) {
                    HighwayNodeFree(g_HighwayRiders[index].nodes[j]);
                }
            }
            state->common.overrideAnimation = 1;
            state->common.overrideSecondAnimation = 1;
            state->common.animation = state->common.crashVariant + 3;
            state->common.frame = 59 - state->common.crashTimer;
            state->common.secondFrame = 59 - state->common.crashTimer;
            state->common.secondAnimation = state->common.crashVariant + 2;
            state->common.motionStep += 0x200;
            state->common.z -= state->common.motionStep;
            object = HighwayObjectSpawn(pos.vx, pos.vy, pos.vz, 2, 0xAA);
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
    if (g_HighwayRiders[0].state.common.status != 5) {
        HighwayRiderDraw(0);
    }
    if (g_HighwayRiders[1].state.common.status != 5) {
        HighwayRiderDraw(1);
    }
    if (g_HighwayRiders[2].state.common.status != 5) {
        HighwayRiderDraw(2);
    }
    if (g_HighwayRiders[3].state.common.status != 5) {
        HighwayRiderDraw(3);
    }
    if (g_HighwayRiders[4].state.common.status != 5) {
        HighwayRiderDraw(4);
    }
    if (g_HighwayRiders[5].state.common.status != 5) {
        HighwayRiderDraw(5);
    }
}

void HighwayRiderDraw(s32 index) {
    HighwayRiderState* state;
    HighwayKawaiState* a;
    HighwayKawaiState* b;
    s32 secondModelIndex;
    s32 modelIndex;
    s32 i;
    // Unused locals account for the original stack frame. Their types do not survive in the code.
    MATRIX unused;

    state = &g_HighwayRiders[index].state;
    secondModelIndex = state->common.secondModelIndex;
    modelIndex = state->common.modelIndex;
    b = &g_HighwayKawaiStates[secondModelIndex];
    a = &g_HighwayKawaiStates[modelIndex];
    for (i = 1; i < state->common.nodeCount; i++) {
        HighwayDrawNode(
            g_HighwayBufferPtr, g_HighwayRiders[index].nodes[i], state->common.nodeOtBias[i] + g_HighwayOtOffset, 0);
    }
    if (modelIndex != 19) {
        if (!state->common.overrideSecondAnimation) {
            a->frame++;
            a->animation = 0;
            a->frame = a->frame % a->lastFrame[0];
        } else {
            a->animation = state->common.secondAnimation;
            a->frame = state->common.secondFrame;
            state->common.overrideSecondAnimation = 0;
        }
        HighwayNodeViewMatrix(g_HighwayBufferPtr, g_HighwayRiders[index].nodes[0], &g_HighwayKawaiStates[modelIndex].m);
        if (HighwaySphereInsidePlanes((VECTOR*)g_HighwayKawaiStates[modelIndex].m.t, g_HighwayModelTable[129]->radius)) {
            g_HighwayKawaiModels[modelIndex].flags = 1;
        } else {
            g_HighwayKawaiModels[modelIndex].flags = 0;
        }
    }
    if (secondModelIndex != 19) {
        if (!state->common.overrideAnimation) {
            b->frame++;
            b->animation = 0;
            b->frame = b->frame % b->lastFrame[0];
        } else {
            b->animation = state->common.animation;
            b->frame = state->common.frame;
            state->common.overrideAnimation = 0;
        }
        HighwayNodeViewMatrix(g_HighwayBufferPtr, g_HighwayRiders[index].nodes[0], &g_HighwayKawaiStates[secondModelIndex].m);
        if (HighwaySphereInsidePlanes((VECTOR*)g_HighwayKawaiStates[modelIndex].m.t, g_HighwayModelTable[129]->radius)) {
            g_HighwayKawaiModels[secondModelIndex].flags = 1;
        } else {
            g_HighwayKawaiModels[secondModelIndex].flags = 0;
        }
    }
}

void HighwayRidersDrawEffects(void) {
    if (g_HighwayRiders[0].state.common.status != 5) {
        HighwayRiderDrawEffects(0);
    }
    if (g_HighwayRiders[1].state.common.status != 5) {
        HighwayRiderDrawEffects(1);
    }
    if (g_HighwayRiders[2].state.common.status != 5) {
        HighwayRiderDrawEffects(2);
    }
    if (g_HighwayRiders[3].state.common.status != 5) {
        HighwayRiderDrawEffects(3);
    }
    if (g_HighwayRiders[4].state.common.status != 5) {
        HighwayRiderDrawEffects(4);
    }
    if (g_HighwayRiders[5].state.common.status != 5) {
        HighwayRiderDrawEffects(5);
    }
}

void HighwayRiderDrawEffects(s32 index) {
    HighwayRiderState* state;

    state = &g_HighwayRiders[index].state;
    switch (state->common.type) {
    case 0:
        if (state->common.turnTimer) {
            state->common.turnTimer--;
            g_HighwayRiders[index].nodes[3]->model =
                g_HighwayModelTable[g_HighwayEffectModels[0] - state->common.turnTimer];
            HighwayDrawNode(
                g_HighwayBufferPtr, g_HighwayRiders[index].nodes[3], state->common.nodeOtBias[3] + g_HighwayOtOffset, 0);
        }
        if (state->common.decisionTimer) {
            state->common.decisionTimer = 0;
            state->common.targetDirection = (state->common.targetDirection + 1) % 3;
            g_HighwayRiders[index].nodes[2]->model =
                g_HighwayModelTable[g_HighwayEffectModels[1] + state->common.targetDirection];
            HighwayDrawNode(
                g_HighwayBufferPtr, g_HighwayRiders[index].nodes[2], state->common.nodeOtBias[2] + g_HighwayOtOffset, 0);
        }
        break;
    case 2:
        if (state->common.turnTimer) {
            state->common.turnTimer--;
            g_HighwayRiders[index].nodes[2]->model =
                g_HighwayModelTable[g_HighwayEffectModels[2] - state->common.turnTimer];
            HighwayDrawNode(
                g_HighwayBufferPtr, g_HighwayRiders[index].nodes[2], state->common.nodeOtBias[2] + g_HighwayOtOffset, 0);
        }
        break;
    case 10:
        if (state->common.lean) {
            state->common.lean--;
            g_HighwayRiders[index].nodes[1]->model =
                g_HighwayModelTable[g_HighwayEffectModels[3] - state->common.lean];
            HighwayDrawNode(
                g_HighwayBufferPtr, g_HighwayRiders[index].nodes[1], state->common.nodeOtBias[2] + g_HighwayOtOffset, 0);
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
        if (sa->common.status == 5) {
            continue;
        }
        HighwayRiderEndpoints(i, &a0, &a1, &ha);
        for (j = i + 1; j < count; j++) {
            sb = &g_HighwayRiders[j].state;
            if (sb->common.status == 5) {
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
        HighwayPlaySfx(SFX_HOLLOW_METAL, 2, 5);
        HighwaySetSlotVolume(0x6F, 2);
        HighwaySetSlotPitch(0, 2);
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
    if (g_HighwayRiders[b].state.common.status == 2 && g_HighwayRiders[a].state.common.status != 2 && a >= 2 &&
        b >= 2) {
        HighwayRiderDamage(a, 15);
    }
    if (g_HighwayRiders[a].state.common.status == 2 && g_HighwayRiders[b].state.common.status != 2 && a >= 2 &&
        b >= 2) {
        HighwayRiderDamage(b, 15);
    }
    if (a == 1 && b) {
        HighwayTruckHit(b, angle);
    }
    if (!a) {
        if (b != 1) {
            HighwayGaugeDamage(0, 0x40);
        }
        if (g_HighwayRiders[b].state.common.status != 2 && b != 1) {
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
    case 1:
        HighwayRiderAngle(&g_HighwayRiders[index], &g_HighwayRiders[1]);
        state->common.status = 1;
        state->common.hitTimer = 18;
        break;
    case 2:
        if (state->common.hp <= 0) {
            g_HighwayScore += 500;
            HighwayPlaySfx(SFX_HIGHWAY_ROAD_SCRAPE, 1, 10);
            state->common.status = 2;
            state->common.crashVariant = rand() % 3;
            state->common.crashTimer = 59;
            state->common.motionStep = 0;
            state->common.nodeCount--;
            if (g_HighwayEnemyCount != 1 && g_HighwayCameraMode == 1) {
                HighwayCameraSetPath(rand() % 2 + 3, 4, 40000);
            }
            g_HighwayEnemyCount--;
        } else {
            state->common.hp -= damage;
            state->common.status = 1;
            state->common.attackTimer = 28;
            if (g_HighwayRiders[index].state.common.secondModelIndex != 19) {
                g_HighwayKawaiStates[g_HighwayRiders[index].state.common.secondModelIndex].flash = 0xFF;
            }
        }
        break;
    case 0:
        break;
    }
}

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
    g_HighwayKawaiStates[g_HighwayRiders[1].state.common.modelIndex].flash = 0xFF;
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

void HighwayEnemyAi(s32 index) {
    HighwayRiderState* state;
    s32 speed;
    s32 toTarget;
    s32 toLeader;
    s32 dist;
    s32 i;
    HighwayRiderState* other;

    state = &g_HighwayRiders[index].state;
    if (state->common.attackEnabled) {
        speed = 4000;
        state->common.direction = 0xC00;
        state->common.velX = ((rcos(state->common.direction) * speed) >> 12) + state->common.velX;
        state->common.velZ = ((rsin(state->common.direction) * speed) >> 11) + state->common.velZ;
        state->common.velX = state->common.velX * 8 / 10;
        state->common.velZ = state->common.velZ * 8 / 10;
        state->common.x += state->common.velX;
        state->common.z += state->common.velZ;
        if (state->common.z < -5000) {
            g_HighwayKawaiModels[state->common.modelIndex].flags = 0;
            g_HighwayKawaiModels[state->common.secondModelIndex].flags = 0;
            state->common.status = 5;
            other = state;
            for (i = 0; i < other->common.allocatedNodes; i++) {
                HighwayNodeFree(g_HighwayRiders[index].nodes[i]);
            }
        }
        return;
    }
    switch (state->common.aiMode) {
    case 10:
        speed = state->common.status != 1 ? 1000 : 0;
        toTarget = HighwayRiderAngle(&g_HighwayRiders[index], &g_HighwayRiders[1]);
        toLeader = HighwayRiderAngle(&g_HighwayRiders[index], &g_HighwayRiders[0]);
        HighwayRiderDistance(&g_HighwayRiders[index], &g_HighwayRiders[1]);
        dist = HighwayRiderDistance(&g_HighwayRiders[index], &g_HighwayRiders[0]);
        switch (g_HighwayEnemyCount) {
        case 1:
            state->common.direction = toTarget;
        case 2:
            state->common.direction = toTarget;
        case 3:
            speed = 1000;
            state->common.direction = toTarget;
            break;
        }
        if (dist < 500 && g_HighwayRiders[0].state.common.attackTimer) {
            speed = 1300;
            state->common.direction = toLeader + 0x800;
        }
        if (state->common.minZ > state->common.z) {
            speed = 2000;
            state->common.direction = 0x400;
        }
        state->common.velX = ((rcos(state->common.direction) * speed) >> 12) + state->common.velX;
        state->common.velZ = ((rsin(state->common.direction) * speed) >> 11) + state->common.velZ;
        state->common.velX = state->common.velX * 8 / 10;
        state->common.velZ = state->common.velZ * 8 / 10;
        state->common.x += state->common.velX;
        state->common.z += state->common.velZ;
        break;
    case 11:
        speed = state->common.status != 1 ? 800 : 0;
        state->common.direction = HighwayRiderAngle(&g_HighwayRiders[index], &g_HighwayRiders[1]);
        if (state->common.minZ > state->common.z) {
            speed = 2000;
            state->common.direction = 0x400;
        }
        state->common.velX = ((rcos(state->common.direction) * speed) >> 12) + state->common.velX;
        state->common.velZ = ((rsin(state->common.direction) * speed) >> 11) + state->common.velZ;
        state->common.velX = state->common.velX * 8 / 10;
        state->common.velZ = state->common.velZ * 8 / 10;
        state->common.x += state->common.velX;
        state->common.z += state->common.velZ;
        break;
    case 12:
        speed = state->common.status != 1 ? 800 : 0;
        toTarget = HighwayRiderAngle(&g_HighwayRiders[index], &g_HighwayRiders[1]);
        toLeader = HighwayRiderAngle(&g_HighwayRiders[index], &g_HighwayRiders[0]);
        if (!state->common.aiTimer && !(rand() % 100)) {
            state->common.aiTimer = rand() % 90;
        }
        if (!state->common.aiTimer) {
            state->common.direction = toTarget;
        } else {
            state->common.direction = toLeader + 0x200;
            state->common.aiTimer--;
        }
        if (state->common.minZ > state->common.z) {
            speed = 2000;
            state->common.direction = 0x400;
        }
        state->common.velX = ((rcos(state->common.direction) * speed) >> 12) + state->common.velX;
        state->common.velZ = ((rsin(state->common.direction) * speed) >> 11) + state->common.velZ;
        state->common.velX = state->common.velX * 8 / 10;
        state->common.velZ = state->common.velZ * 8 / 10;
        state->common.x += state->common.velX;
        state->common.z += state->common.velZ;
        break;
    }
    if (state->common.z > state->common.maxZ) {
        state->common.z = state->common.maxZ;
    }
}

void HighwayPropsInit(void) {
    s32 offset;
    s32 i;

    if (!g_HighwayArcadeMode) {
        g_HighwayPropData = g_HighwayCourses[0].propData;
        g_HighwayPropScripts[0] = g_HighwayCourses[0].propScripts[0];
        g_HighwayPropScripts[1] = g_HighwayCourses[0].propScripts[1];
        g_HighwayPropScripts[2] = g_HighwayCourses[0].propScripts[2];
        g_HighwayPropScripts[3] = g_HighwayCourses[0].propScripts[3];
        g_HighwayPropScripts[4] = g_HighwayCourses[0].propScripts[4];
        g_HighwayPropScripts[5] = g_HighwayCourses[0].propScripts[5];
        g_HighwayPropScripts[6] = g_HighwayCourses[0].propScripts[6];
        g_HighwayPropScripts[7] = g_HighwayCourses[0].propScripts[7];
        g_HighwayPropScripts[8] = g_HighwayCourses[0].propScripts[8];
        g_HighwayPropScripts[9] = g_HighwayCourses[0].propScripts[9];
    } else {
        g_HighwayPropData = g_HighwayCourses[1].propData;
        g_HighwayPropScripts[0] = g_HighwayCourses[1].propScripts[0];
        g_HighwayPropScripts[1] = g_HighwayCourses[1].propScripts[1];
        g_HighwayPropScripts[2] = g_HighwayCourses[1].propScripts[2];
        g_HighwayPropScripts[3] = g_HighwayCourses[1].propScripts[3];
        g_HighwayPropScripts[4] = g_HighwayCourses[1].propScripts[4];
        g_HighwayPropScripts[5] = g_HighwayCourses[1].propScripts[5];
        g_HighwayPropScripts[6] = g_HighwayCourses[1].propScripts[6];
        g_HighwayPropScripts[7] = g_HighwayCourses[1].propScripts[7];
        g_HighwayPropScripts[8] = g_HighwayCourses[1].propScripts[8];
        g_HighwayPropScripts[9] = g_HighwayCourses[1].propScripts[9];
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
    u8 a;
    u8 b;
    u8 c;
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
    HighwayPropPatternGet(g_HighwayPropPattern[index], g_HighwayPropPatternPos[index], &a, &b, &c);
    g_HighwayPropPatternPos[index]++;
    if (g_HighwayPropPatternPos[index] == g_HighwayPropPatternLen[index]) {
        g_HighwayPropPatternPos[index] = 0;
        if (!--g_HighwayPropRepeat[index]) {
            g_HighwayPropNeedNext[index] = 1;
        }
    }
    *modelId = a;
    *offset = g_HighwayPropOffset[index];
    *height = g_HighwayPropHeight[index];
    *flags = g_HighwayPropFlags[index];
    *yaw = g_HighwayPropYaw[index];
}

void HighwayPropPatternGet(u8 table, u8 index, u8* first, u8* second, u8* unused) {
    u8* entry;

    entry = &g_HighwayPropPatterns[table][index * 3];
    *first = entry[0];
    *second = entry[1];
}

void HighwayCameraInit(void) {
    g_HighwayCameraMode = 1;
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

void HighwayCameraUpdate(s32 trackPos) {
    // Unused locals account for the original stack frame. Their types do not survive in the code.
    MATRIX unused0;
    SVECTOR unused1;
    VECTOR d;
    VECTOR n;
    // Unused locals account for the original stack frame. Their types do not survive in the code.
    VECTOR unused2;
    SVECTOR rot;
    SVECTOR outRot;
    SVECTOR near;
    SVECTOR far;
    // Unused locals account for the original stack frame. Their types do not survive in the code.
    VECTOR unused3;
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
    VectorNormal(&delta[0], &norm[0]);
    pan = g_HighwayCameraYaw + (0x400 - ratan2(norm[0].vz, norm[0].vx));
    if (pan > 0x800) {
        pan -= 0x1000;
    }
    if (pan < -0x800) {
        pan += 0x1000;
    }
    pan >>= 2;
    pan += 0x40;
    if (pan >= 0x80) {
        pan = 0x7F;
    }
    if (pan < 0) {
        pan = 0;
    }
    if (vol[0] > 90) {
        vol[0] = 90;
    }
    if (vol[0] < 0) {
        vol[0] = 0;
    }
    g_HighwayEngineVolumeCopy = g_HighwayEngineVolume = 0x7F - vol[0];
    HighwaySetSlotPan(pan, 2);
    HighwaySetSlotPan(pan, 4);
    HighwaySetSlotVolume(g_HighwayEngineVolume, 1);
    HighwaySetSlotVolume(g_HighwayEngineVolume, 4);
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
        if (dist[i] < g_HighwayNearestRiderDist && i > 0 && state->common.status != 5) {
            g_HighwayNearestRiderDist = dist[i];
        }
        if (dist[i] < g_HighwayNearestEnemyDist && i >= 2 && state->common.status != 5) {
            g_HighwayNearestEnemy = i;
            g_HighwayNearestEnemyDist = dist[i];
        }
    }
    if (g_HighwayNearestEnemy) {
        VectorNormal(&delta[g_HighwayNearestEnemy], &norm[g_HighwayNearestEnemy]);
        pan = g_HighwayCameraYaw + (0x400 - ratan2(norm[g_HighwayNearestEnemy].vz, norm[g_HighwayNearestEnemy].vx));
        if (pan > 0x800) {
            pan -= 0x1000;
        }
        if (pan < -0x800) {
            pan += 0x1000;
        }
        pan >>= 2;
        pan += 0x40;
        if (pan >= 0x80) {
            pan = 0x7F;
        }
        if (pan < 0) {
            pan = 0;
        }
        if (vol[g_HighwayNearestEnemy] > 90) {
            vol[g_HighwayNearestEnemy] = 90;
        }
        if (vol[g_HighwayNearestEnemy] < 0) {
            vol[g_HighwayNearestEnemy] = 0;
        }
        g_HighwayEnemyEngineVolume = 0x7F - vol[g_HighwayNearestEnemy];
        HighwaySetSlotPan(pan, 3);
        HighwaySetSlotVolume(g_HighwayEnemyEngineVolume, 3);
    } else {
        HighwaySetSlotVolume(0, 3);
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
    case 1:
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
    case 4:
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
            g_HighwayCameraMode = 1;
        }
        if (g_HighwayArcadeMode == 1) {
            if (g_HighwayCameraEye.vy >= -2899 && g_HighwayBanner == 2) {
                g_HighwayOtOffset = 300;
            } else {
                g_HighwayOtOffset = 0;
            }
        }
        break;
    case 5:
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
    case 0:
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
    g_HighwayCameraMatrices->m[1].t[0] = d.vx;
    g_HighwayCameraMatrices->m[1].t[1] = d.vy;
    g_HighwayCameraMatrices->m[1].t[2] = d.vz;
    g_HighwayCameraMatrices->rot[0].vz = -outRot.vz;
    g_HighwayCameraRolled = g_HighwayCameraMatrices->rot[0].vz != 0;
    RotMatrix(&g_HighwayCameraMatrices->rot[0], &g_HighwayCameraMatrices->m[3]);
    RotMatrix(&rot, &g_HighwayCameraMatrices->m[2]);
    CompMatrix(&g_HighwayCameraMatrices->m[2], &g_HighwayCameraMatrices->m[1], &g_HighwayCameraMatrices->m[0]);
    CompMatrix(&g_HighwayCameraMatrices->m[2], &g_HighwayCameraMatrices->m[1], &g_HighwayCameraMatrices->m[4]);
    CompMatrix(&g_HighwayCameraMatrices->m[3], &g_HighwayCameraMatrices->m[0], &g_HighwayCameraMatrices->m[0]);
    g_HighwayCameraYaw = rot.vy;
}

void HighwayCameraHook(void) {}

void HighwayCameraSetPath(s32 pathIndex, u8 mode, s32 position) {
    g_HighwayCameraMode = mode;
    HighwayPathLoad(pathIndex);
    g_HighwayCameraPathPos = 0;
    g_HighwayCameraPathStep = position;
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

// Sample a path at a 16.16 position, like JetPathSample.
void HighwayPathSample(u32 pathPosition, SVECTOR* path, VECTOR* position, u8 flag) {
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
    if (!flag) {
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
    g_HighwayPadAction = 0;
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
        g_HighwayPadAction = 0;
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
            g_HighwayPadAction = 1;
        }
        if (g_HighwayPadKeys & PAD_CIRCLE) {
            g_HighwayPadAction = 2;
        }
    }
}
