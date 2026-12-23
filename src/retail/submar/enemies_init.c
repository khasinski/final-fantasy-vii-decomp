//! PSYQ=3.3 CC1=2.7.2 COMM=true FORCE_ADDR=true

#include "submar.h"

// Puts the enemies at their places in the file of the level.
void SubInitEnemies(SubEnemyStart* start) {
    SubEnemy* enemy;

    enemy = g_SubEnemies;
    g_SubEnemyTotal = 0;
    g_SubEnemySunk = 0;
    g_SubEnemySinking = 0;
    g_SubTotalEnemyHp = 0;
    do {
        enemy->pos.vx = SUB_CELLS_TO_POS(start->x);
        enemy->pos.vy = SUB_CELLS_TO_POS(start->y);
        enemy->pos.vz = SUB_CELLS_TO_POS(start->z);
#ifndef RETAIL_JP
        enemy->cell = SubCellAt(enemy->pos.vx >> 12, enemy->pos.vz >> 12);
#endif
        enemy->hp = start->hp;
        enemy->rot.vx = start->rx;
        enemy->rot.vy = start->ry;
        enemy->rot.vz = start->rz;
        enemy->speed = start->speed;
        enemy->targetSpeed = start->targetSpeed;
        enemy->flags = start->flags;
        if (start->flags & SUB_ENEMY_ALIVE) {
            enemy->waypoint = &g_SubWaypoints[start->waypoint];
            enemy->model = &g_SubModels[start->model];
            g_SubEnemyTotal++;
            g_SubTotalEnemyHp += start->hp;
        }
        start++;
        enemy++;
    } while (enemy < &g_SubEnemies[SUB_ENEMIES]);
}
