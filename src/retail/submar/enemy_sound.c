//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include <common.h>

typedef struct {
    /* 0x00 */ u8 pad00[0x34];
    /* 0x34 */ u32 flags;
    /* 0x38 */ u32 lockState;
    /* 0x3C */ s32 lockTimer;
    /* 0x40 */ s32 dist;
    /* 0x44 */ s32 fwdDot;
    /* 0x48 */ s32 sideDot;
#ifdef RETAIL_JP
    /* 0x4C */ u8 pad4C[0x24];
#else
    /* 0x4C */ u8 pad4C[0x28];
#endif
} SubmarEnemySnd;

typedef struct {
    /* 0x00 */ u8 pad00[0x9C];
    /* 0x9C */ u32 soundFlags;
} SubmarPlayerSnd;

typedef struct {
    /* 0x00 */ s16 cmd;
    /* 0x02 */ u16 pad02;
    /* 0x04 */ s32 param1;
    /* 0x08 */ s32 param2;
} SubmarSoundCmd;

extern SubmarEnemySnd g_SubmarEnemies[12];
extern SubmarPlayerSnd g_SubmarPlayer;
extern s32 g_SubmarSinCos[4096];
extern SubmarSoundCmd g_SubmarSoundCmd;

void SubmarSubmitSound(void);

#ifdef RETAIL_JP
#define SUB_SND_RANGE 320
#define SUB_SND_FLAG_LOCK 0x400
#define SUB_SND_FLAG_NEAR 0x100
#define SUB_SND_VOL_DIV 4
#define SUB_SND_PARAM1 2
#else
#define SUB_SND_RANGE 256
#define SUB_SND_FLAG_LOCK 0x4000
#define SUB_SND_FLAG_NEAR 0x1000
#define SUB_SND_VOL_DIV 2
#define SUB_SND_PARAM1 4
#endif

void SubmarUpdateEnemySound(void) {
    s32 count;
    s32 panSum;
    s32 volSum;
    s32 weight;
    s32 dot;
    s32 pan;
    SubmarEnemySnd* enemy;
    SubmarPlayerSnd* player;

    count = 0;
    volSum = 0;
    panSum = 0;
    player = &g_SubmarPlayer;
    enemy = g_SubmarEnemies;
    do {
        if (enemy->flags & 3) {
            if (enemy->lockState & 0xF00) {
                player->soundFlags |= SUB_SND_FLAG_LOCK;
            }
            weight = enemy->dist;
            weight = SUB_SND_RANGE - weight;
            if (weight >= 0) {
                dot = enemy->fwdDot;
                count++;
                if (dot < -2048 && (enemy->flags & 8)) {
                    player->soundFlags |= SUB_SND_FLAG_NEAR;
                }
                if (dot < 0) {
                    dot = -dot;
                }
                dot /= 4;
                pan = g_SubmarSinCos[dot & 0xFFF];
                pan >>= 17;
                if (enemy->sideDot < 0) {
                    pan = -pan;
                }
                panSum += pan * weight;
                volSum += weight * weight;
            }
        }
        enemy++;
    } while (enemy < &g_SubmarEnemies[12]);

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

    g_SubmarSoundCmd.cmd = 0xA5;
    g_SubmarSoundCmd.param1 = SUB_SND_PARAM1;
    g_SubmarSoundCmd.param2 = volSum;
    SubmarSubmitSound();
    g_SubmarSoundCmd.cmd = 0xAD;
    g_SubmarSoundCmd.param1 = SUB_SND_PARAM1;
    g_SubmarSoundCmd.param2 = panSum;
    SubmarSubmitSound();
}
