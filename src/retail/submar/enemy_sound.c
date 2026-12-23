//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include "submar.h"

void SubUpdateEnemySound(void) {
    s32 count;
    s32 panSum;
    s32 volSum;
    s32 weight;
    s32 dot;
    s32 pan;
    SubEnemy* enemy;
    SubPlayer* player;

    count = 0;
    volSum = 0;
    panSum = 0;
    player = &g_SubPlayer;
    enemy = g_SubEnemies;
    do {
        if (enemy->flags & 3) {
            if (enemy->lockState & 0xF00) {
                player->alerts |= SUB_ALERT_ENEMY;
            }
            weight = enemy->dist;
            weight = SUB_SND_RANGE - weight;
            if (weight >= 0) {
                dot = enemy->fwdDot;
                count++;
                if (dot < -2048 && (enemy->flags & 8)) {
                    player->alerts |= SUB_ALERT_ENEMY_NEAR;
                }
                if (dot < 0) {
                    dot = -dot;
                }
                dot /= 4;
                pan = g_SubSinCos[dot & 0xFFF];
                pan >>= 17;
                if (enemy->sideDot < 0) {
                    pan = -pan;
                }
                panSum += pan * weight;
                volSum += weight * weight;
            }
        }
        enemy++;
    } while (enemy < &g_SubEnemies[12]);

    if (count != 0) {
        panSum /= 256;
        volSum /= 256;
        panSum /= count;
        volSum /= count;
        panSum /= 32;
        volSum /= SUB_SND_VOL_DIV;
        if (panSum < -64) {
            panSum = -64;
        }
        if (panSum >= 64) {
            panSum = 63;
        }
    }

    volSum += 24;
    panSum += 64;
    if (volSum >= 128) {
        volSum = 127;
    }

    g_AkaoCmd.opcode = 0xA5;
    g_AkaoCmd.params[0] = SUB_SND_PARAM1;
    g_AkaoCmd.params[1] = volSum;
    AkaoExec();
    g_AkaoCmd.opcode = 0xAD;
    g_AkaoCmd.params[0] = SUB_SND_PARAM1;
    g_AkaoCmd.params[1] = panSum;
    AkaoExec();
}
