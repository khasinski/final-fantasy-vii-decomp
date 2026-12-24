//! PSYQ=3.3

#include "highway_private.h"

// Mark every object free and rebuild the object index free list.
void HighwayObjectsInit(void) {
    s32 i;

    for (i = 0; i < LEN(g_HighwayObjects); i++) {
        g_HighwayObjects[i].index = -1;
        g_HighwayObjects[i].active = 0;
    }
    g_HighwayNextFreeObject = 0;
    for (i = 0; i < LEN(g_HighwayObjectFreeList); i++) {
        g_HighwayObjectFreeList[i] = i + 1;
    }
}

// Allocate an object from a spawn template, like JetObjectAlloc.
s16 HighwayObjectAlloc(HighwayObject* spawn, s16 parentIndex) {
    s16 index;
    s16 modelId;

    if (g_HighwayObjectCount < LEN(g_HighwayObjects) - 1) {
        g_HighwayObjectCount++;
        index = HighwayObjectIndexAlloc();
        g_HighwayObjects[index] = *spawn;
        modelId = spawn->modelId;
        g_HighwayObjects[index].active = 1;
        g_HighwayObjects[index].index = index;
        if (!parentIndex) {
            g_HighwayObjects[index].node =
                RideNodeAlloc(modelId, 0, 0, 1, &g_RideRootNode, spawn->position.vx, spawn->position.vy,
                              spawn->position.vz, spawn->rotation.vx, spawn->rotation.vy, spawn->rotation.vz);
        } else {
            g_HighwayObjects[index].node = RideNodeAlloc( modelId, 0, 0, 1, g_HighwayObjects[parentIndex].node,
                                                         spawn->position.vx, spawn->position.vy, spawn->position.vz,
                                                         spawn->rotation.vx, spawn->rotation.vy, spawn->rotation.vz);
        }
    }
    return index;
}

// Free an object and its node, like JetObjectFree.
inline void HighwayObjectFree(HighwayObject* object) {
    if (object->index != -1) {
        g_HighwayObjectCount--;
        RideNodeFree(object->node);
        HighwayObjectIndexFree(object->index);
        object->index = -1;
        object->active = 0;
    }
}

s16 HighwayObjectIndexAlloc(void) {
    s16 index;

    index = g_HighwayNextFreeObject;
    g_HighwayNextFreeObject = g_HighwayObjectFreeList[index];

    return index;
}

void HighwayObjectIndexFree(s16 index) {
    g_HighwayObjectFreeList[index] = g_HighwayNextFreeObject;
    g_HighwayNextFreeObject = index;
}

void HighwayObjectsUpdate(HighwayBuffer* db) {
    VECTOR unused; // Only the size of the stack frame shows it; before or behind the other locals makes no difference.
    HighwayObject* obj;
    HighwayRiderState* state;
    s32 i;
    u8 order;
    u8 drawMode;
    u16 otIndex;

    for (i = 0; i < LEN(g_HighwayObjects); i++) {
        otIndex = 0;
        obj = &g_HighwayObjects[i];
        if (!obj->active) {
            continue;
        }
        order = 2;
        drawMode = 0;
        switch (obj->type) {
        case HIGHWAY_OBJECT_SMOKE:
            state = &g_HighwayRiders[obj->riderIndex].state;
            if (!obj->initialized) {
                obj->initialized = 1;
                obj->age = 0;
                obj->forwardOffset = 0;
                obj->verticalOffset = 0;
            }
            HighwayTrackSample(g_HighwayTrackPos + obj->forwardOffset + (state->common.z >> 8), state->common.x >> 8,
                               &obj->position, &obj->rotation);
            obj->age++;
            obj->forwardOffset -= 40;
            obj->verticalOffset += rand() % 20;
            obj->position.vy -= obj->verticalOffset;
            if (obj->age > 10) {
                HighwayObjectFree(obj);
            }
            break;
        case HIGHWAY_OBJECT_CRASH_FLASH:
            if (!obj->initialized) {
                obj->initialized = 1;
                obj->age = 0;
                obj->forwardOffset = 0;
                obj->verticalOffset = 0;
                obj->frame = 0;
            }
            obj->frame = (obj->frame + 1) % 3;
            obj->currentModel = obj->frame + HIGHWAY_MODEL_CRASH_FLASH;
            obj->node->model = g_RideModelTable[obj->currentModel];
            obj->age++;
            if (obj->age >= 3) {
                HighwayObjectFree(obj);
            }
            break;
        case HIGHWAY_OBJECT_FLASH:
            if (!obj->initialized) {
                obj->initialized = 1;
                obj->age = 0;
                obj->forwardOffset = 0;
                obj->verticalOffset = 0;
                obj->frame = 0;
            }
            obj->frame = (obj->frame + 1) % 3;
            obj->currentModel = obj->frame + HIGHWAY_MODEL_FLASH;
            obj->node->model = g_RideModelTable[obj->currentModel];
            obj->age++;
            if (obj->age >= 2) {
                HighwayObjectFree(obj);
            }
            break;
        case HIGHWAY_OBJECT_TUMBLE:
            if (!obj->initialized) {
                obj->initialized = 1;
                obj->age = 0;
                obj->forwardOffset = 0;
                obj->verticalOffset = -30;
                obj->frame = 0;
            }
            obj->frame++;
            obj->rotation.vy += 0x100;
            obj->position.vy += obj->verticalOffset;
            obj->verticalOffset++;
            obj->age++;
            if (obj->age > 60) {
                HighwayObjectFree(obj);
            }
            break;
        }
        obj->node->m.t[0] = obj->position.vx;
        obj->node->m.t[1] = obj->position.vy;
        obj->node->m.t[2] = obj->position.vz;
        if (!order) {
            RotMatrixYXZ(&obj->rotation, &obj->node->m);
        }
        if (order == 1) {
            RotMatrixZYX(&obj->rotation, &obj->node->m);
        }
        if (order == 2) {
            RotMatrix(&obj->rotation, &obj->node->m);
        }
        if (!drawMode) {
            HighwayDrawNode(db, obj->node, (s16)otIndex, 0);
        }
    }
}

HighwayObject* HighwayObjectSpawn(s16 x, s16 y, s16 z, s16 type, s16 modelId) {
    g_HighwayObjectTemplate.position.vx = x;
    g_HighwayObjectTemplate.position.vy = y;
    g_HighwayObjectTemplate.position.vz = z;
    g_HighwayObjectTemplate.type = type;
    g_HighwayObjectTemplate.initialized = 1;
    g_HighwayObjectTemplate.unusedA8 = 0;
    g_HighwayObjectTemplate.modelId = modelId;
    return &g_HighwayObjects[HighwayObjectAlloc(&g_HighwayObjectTemplate, 0)];
}
