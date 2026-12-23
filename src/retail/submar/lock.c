//! PSYQ=3.3 CC1=2.7.2 COMM=true FORCE_ADDR=true

#include "submar.h"

// Keeps the lock on an enemy as long as it is seen ahead, or goes on to the nearest one that is ready.
void SubUpdateLock(void) {
    SubEnemy* enemy;
    SubEnemy* nearest;
    s32 dist;

    enemy = g_SubEnemies;
    do {
        if (enemy->lockState & SUB_LOCK_ON) {
            if (!(enemy->flags & SUB_ENEMY_SEEN)) {
                enemy->lockState = 0;
                enemy->lockTimer = 0;
                break;
            }
            if (enemy->flags & SUB_ENEMY_AHEAD) {
                return;
            }
            enemy->lockState = SUB_LOCK_SEEN;
            enemy->lockTimer = SUB_LOCK_TIME;
            break;
        }
        enemy++;
    } while (enemy < &g_SubEnemies[SUB_ENEMIES]);

    dist = 0x7FFFFFFF;
    nearest = NULL;
    enemy = g_SubEnemies;
    do {
        if ((enemy->flags & (SUB_ENEMY_SEEN | SUB_ENEMY_AHEAD)) == (SUB_ENEMY_SEEN | SUB_ENEMY_AHEAD) &&
            (enemy->lockState & SUB_LOCK_READY)) {
            if (enemy->dist < dist) {
                dist = enemy->dist;
                nearest = enemy;
            }
        }
        enemy++;
    } while (enemy < &g_SubEnemies[SUB_ENEMIES]);
    if (nearest != NULL) {
        nearest->lockState = SUB_LOCK_ON;
        nearest->lockTimer = SUB_LOCK_TIME;
    }
}
