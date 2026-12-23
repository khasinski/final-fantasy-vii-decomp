//! PSYQ=3.3 CC1=2.6.3
#include "gaisei.h"

extern s16 g_MagicGroundModel[];
extern SVECTOR g_MagicRestPositions[ACTOR_COUNT];
extern s16 g_MagicNearestVertices[ACTOR_COUNT];

// Finds the vertex of the ground under each actor.
void MagicFindVertices(void) {
    VECTOR actor;
    VECTOR vertex;
    VECTOR square;
    s16* model = g_MagicGroundModel;
    s16 count = model[0] / 8;
    SVECTOR* vertices = (SVECTOR*)&model[2];
    SVECTOR* place;
    SVECTOR* rest;
    SVECTOR* ground;
    u32 nearest;
    u32 distance;
    s16 found;
    s16 slot;
    s16 i;

    for (slot = 0; slot < ACTOR_COUNT; slot++) {
        // Both bases are pointers in the loop: the original loads them once, before it.
        SVECTOR* rests = g_MagicRestPositions;
        SVECTOR* trans = &g_BattleModels[0].rootTrans;

        rest = &rests[slot];
        place = (SVECTOR*)((u8*)trans + slot * sizeof(BattleModel));
        rest->vx = place->vx;
        rest->vy = place->vy;
        rest->vz = place->vz;
        actor.vx = place->vx;
        actor.vy = place->vy;
        actor.vz = place->vz;
        nearest = -1;
        found = 0;
        actor.vx -= g_MagicCenter.vx;
        actor.vy = 0;
        actor.vz -= g_MagicCenter.vz;
        for (i = 0; i < count; i++) {
            ground = &vertices[i];
            vertex.vx = ground->vx;
            vertex.vy = ground->vy;
            vertex.vz = ground->vz;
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
