//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include "submar.h"

// Warns of enemies, and sets the volume and the side of their engines: the nearer they are, the more they count.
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
        if (enemy->flags & SUB_ENEMY_PRESENT) {
            if (enemy->lockState & SUB_LOCK_MASK) {
                player->alerts |= SUB_ALERT_ENEMY;
            }
            weight = enemy->dist;
            weight = SUB_SND_RANGE - weight;
            if (weight >= 0) {
                dot = enemy->fwdDot;
                count++;
                if (dot < -2048 && (enemy->flags & SUB_ENEMY_AIMS)) {
                    player->alerts |= SUB_ALERT_ENEMY_NEAR;
                }
                if (dot < 0) {
                    dot = -dot;
                }
                dot /= 4;
                // Half the cosine: a sound from ahead or behind is in the middle.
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
    } while (enemy < &g_SubEnemies[SUB_ENEMIES]);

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
    panSum += AKAO_PAN_CENTER;
    if (volSum >= 128) {
        volSum = 127;
    }

    g_AkaoCmd.opcode = AKAO_SLIDE_VOL_BALANCE_SLOT1;
    g_AkaoCmd.params[0] = SUB_SND_STEPS;
    g_AkaoCmd.params[1] = volSum;
    AkaoExec();
    g_AkaoCmd.opcode = AKAO_SLIDE_PAN_SLOT1;
    g_AkaoCmd.params[0] = SUB_SND_STEPS;
    g_AkaoCmd.params[1] = panSum;
    AkaoExec();
}
