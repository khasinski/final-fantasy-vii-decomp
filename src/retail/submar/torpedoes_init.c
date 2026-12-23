//! PSYQ=3.3 CC1=2.7.2 COMM=true FORCE_ADDR=true

#include "submar.h"

#define setVec(v, x, y, z) ((v)->vx = (x), (v)->vy = (y), (v)->vz = (z))

// Frees all torpedoes and gives them the speed of their side.
void SubInitTorpedoes(void) {
    u32 i;

    for (i = 0; i < SUB_TORPEDOES; i++) {
        setVec(&g_SubTorpedoes[i].pos, 0, 0, 0);
        setVec(&g_SubTorpedoes[i].targetPos, 0, 0, 0);
        setVec(&g_SubTorpedoes[i].rot, 0, 0, 0);
        setVec(&g_SubTorpedoes[i].dir, 0, 0, 0x1000);
        setVec(&g_SubTorpedoes[i].targetRot, 0, 0, 0);
        setVec(&g_SubTorpedoes[i].targetDir, 0, 0, 0x1000);
        g_SubTorpedoes[i].targetDist = 0;
        g_SubTorpedoes[i].aim = 0x1000;
        g_SubTorpedoes[i].speed = 0;
        g_SubTorpedoes[i].life = 0;
        g_SubTorpedoes[i].hitDist = 0x20;
        g_SubTorpedoes[i].flags = SUB_TORPEDO_FREE;
        g_SubTorpedoes[i].cell = 0;
        g_SubTorpedoes[i].target = NULL;
    }
    for (i = 0; i < SUB_PLAYER_TORPEDOES; i++) {
        g_SubTorpedoes[i].maxSpeed = g_SubPlayerSpec.speed;
    }
    for (i = SUB_PLAYER_TORPEDOES; i < SUB_TORPEDOES; i++) {
        g_SubTorpedoes[i].maxSpeed = g_SubEnemySpec.speed;
    }
    g_SubMisses = 0;
}
