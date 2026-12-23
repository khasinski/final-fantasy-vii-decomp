//! PSYQ=3.3 CC1=2.7.2 COMM=true FORCE_ADDR=true

#include "submar.h"
#include <inline_c.h>

void SubDrawEnemies(void) {
    SubEnemy* enemy;
    void* pkt;

    pkt = g_SubModelPrims[g_SubBuffer];
    enemy = g_SubEnemies;
    do {
        if ((enemy->flags & SUB_ENEMY_SINKING) ||
            ((enemy->flags & 3) && (enemy->flags & SUB_ENEMY_SEEN) && (enemy->lockState & SUB_LOCK_MASK))) {
            g_SubDrawPos.vx = enemy->pos.vx >> 12;
            g_SubDrawPos.vy = enemy->pos.vy >> 12;
            g_SubDrawPos.vz = enemy->pos.vz >> 12;
            g_SubDrawRot.vx = enemy->rot.vx;
            g_SubDrawRot.vy = enemy->rot.vy;
            g_SubDrawRot.vz = enemy->rot.vz;
            pkt = SubDrawModel(pkt, enemy->model);
        }
        enemy++;
    } while (enemy < &g_SubEnemies[12]);

    gte_SetRotMatrix(&g_SubViewMatrix);
    gte_SetTransMatrix(&g_SubViewMatrix);
}
