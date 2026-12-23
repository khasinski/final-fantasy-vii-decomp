//! PSYQ=3.3 CC1=2.6.3
// gaisei 0x226c: 28 instructions differ, three of its base addresses stay in registers
#include "gaisei.h"

extern s16 g_MagicGroundModel[];
extern SVECTOR g_MagicRestPositions[ACTOR_COUNT];
extern s16 g_MagicNearestVertices[ACTOR_COUNT];

// Finds the vertex of the ground under each actor.
void MagicFindVertices(void) {
    VECTOR actor;
    VECTOR vertex;
    VECTOR square;
    s32* model = (s32*)g_MagicGroundModel;
    s16 count = *(s16*)model++ / 8;
    SVECTOR* vertices = (SVECTOR*)model;
    SVECTOR* place;
    SVECTOR* rest;
    u32 nearest;
    u32 distance;
    s16 found;
    s16 slot;
    s16 i;
    SVECTOR* places = g_MagicRestPositions;

    for (slot = 0; slot < ACTOR_COUNT; slot++) {
        place = &g_BattleModels[slot].rootTrans;
        rest = &places[slot];
        rest->vx = place->vx;
        rest->vy = place->vy;
        rest->vz = place->vz;
        actor.vx = place->vx;
        actor.vy = place->vy;
        actor.vz = place->vz;
        nearest = -1;
        found = 0;
        actor.vy = 0;
        actor.vx -= g_MagicCenter.vx;
        actor.vz -= g_MagicCenter.vz;
        for (i = 0; i < count; i++) {
            vertex.vx = vertices[i].vx;
            vertex.vy = vertices[i].vy;
            vertex.vz = vertices[i].vz;
            vertex.vx -= actor.vx;
            vertex.vz -= actor.vz;
            square.vx = vertex.vx * vertex.vx;
            square.vz = vertex.vz * vertex.vz;
            distance = square.vx + square.vz;
            if (distance < nearest) {
                nearest = distance;
                found = i;
            }
        }
        g_MagicNearestVertices[slot] = found;
    }
}
