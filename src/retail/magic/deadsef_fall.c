//! PSYQ=3.3 CC1=2.6.3
#include "deadsef.h"

#define FALL_TIME 40
#define FADE_TIME 20

typedef struct {
    SVECTOR angles;
    VECTOR scale;
    MATRIX matrix;
} MagicFallWork;

extern MagicFallWork* g_MagicFallWork;
extern SVECTOR g_MagicActorPos;

// Moves the loose faces towards the centre and shrinks them on the way.
void MagicMoveShards(s32 now) {
    s32 i;
    s32 j;
    s32 time;

    g_MagicFallWork->angles.vz = g_MagicFallWork->angles.vx = g_MagicFallWork->angles.vy = 0;
    RotMatrixYXZ(&g_MagicFallWork->angles, &g_MagicFallWork->matrix);
    g_MagicFallWork->scale.vz = g_MagicFallWork->scale.vx = g_MagicFallWork->scale.vy = 0x1000;
    ScaleMatrix(&g_MagicFallWork->matrix, &g_MagicFallWork->scale);
    for (i = 0; i < DEAD_SHARDS; i++) {
        time = now - g_MagicShardStart[i].time;
        if (time >= 0) {
            if (time < FALL_TIME) {
                g_MagicShardStart[i].speed = (g_MagicShardStart[i].speed * 15 >> 4) - 5;
                g_MagicShardPos[i].vz += g_MagicShardStart[i].speed;
                g_MagicFallWork->angles.vx = g_MagicShardPos[i].vx - g_MagicActorPos.vx;
                g_MagicFallWork->angles.vy = g_MagicShardPos[i].vy - g_MagicActorPos.vy;
                ApplyMatrixSV(&g_MagicFallWork->matrix, &g_MagicFallWork->angles, &g_MagicFallWork->angles);
                g_MagicShardPos[i].vx = g_MagicFallWork->angles.vx + g_MagicActorPos.vx;
                g_MagicShardPos[i].vy = g_MagicFallWork->angles.vy + g_MagicActorPos.vy;
                for (j = 0; j < 4; j++) {
                    g_MagicShards[i].corners[j].vx = g_MagicShards[i].corners[j].vx * 15 >> 4;
                    g_MagicShards[i].corners[j].vy = g_MagicShards[i].corners[j].vy * 15 >> 4;
                }
                g_MagicShards[i].corners[0].vz += 20;
                g_MagicShards[i].corners[2].vz -= 20;
                g_MagicShardFade[i] = time * 0x1000 / FALL_TIME;
            } else if ((time -= FALL_TIME) < FADE_TIME) {
                g_MagicShardPos[i].vz -= 500;
            } else if (time == FADE_TIME) {
                for (j = 0; j < 4; j++) {
                    g_MagicShards[i].corners[j].vx = g_MagicShards[i].corners[j].vy = g_MagicShards[i].corners[j].vz =
                        0;
                }
            }
        }
    }
}
