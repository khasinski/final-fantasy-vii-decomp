//! PSYQ=3.3 CC1=2.7.2 COMM=true FORCE_ADDR=true

#include "aim.h"

// Turns the enemies to the next point of their way.
void SubAimEnemies(void) {
    SubEnemy* enemy;
    AimWork* work;
    s32 x;
    s32 yz;

    work = AIM_WORK;
    enemy = g_SubEnemies;
    do {
        if (enemy->flags & SUB_ENEMY_PRESENT) {
            work->dir.vx = (enemy->waypoint->x - enemy->pos.vx) >> 12;
            work->dir.vy = (enemy->waypoint->y - enemy->pos.vy) >> 12;
            work->dir.vz = (enemy->waypoint->z - enemy->pos.vz) >> 12;
            SubNormalize(&work->dir);

            // The outer product of the direction and the first axis that is not parallel to it.
            x = work->dir.vx;
            yz = work->dir.vy;
            gte_ctc2(x, 0);
            gte_ctc2(yz, 2);
            yz = work->dir.vz;
            gte_ctc2(yz, 4);
            gte_ldlvl3(&g_SubUp);
            gte_op0();
            gte_stmac(&work->side);
            if (SubNormalize(&work->side) == 0) {
                gte_ldlvl3(&g_SubAxisZ);
                gte_op0();
                gte_stmac(&work->side);
                if (SubNormalize(&work->side) == 0) {
                    gte_ldlvl3(&g_SubAxisX);
                    gte_op0();
                    gte_stmac(&work->side);
                    SubNormalize(&work->side);
                }
            }

            gte_ldflat(&work->dir);
            gte_sqr0();
            enemy->targetRot.vx = -SubAtan2(work->dir.vy, SubLengthXZ());
            enemy->targetRot.vy = -SubAtan2(work->side.vz, work->side.vx);
            enemy->targetRot.vz = 0;
        }
        enemy++;
    } while (enemy < &g_SubEnemies[SUB_ENEMIES]);
}

#include "vector.inc"
