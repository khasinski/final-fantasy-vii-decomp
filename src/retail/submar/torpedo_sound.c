//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include <common.h>

typedef struct {
    /* 0x00 */ u8 pad00[0x58];
    /* 0x58 */ s32 dist;
    /* 0x5C */ s32 sideDot;
    /* 0x60 */ s32 fwdDot;
    /* 0x64 */ u8 pad64[0x18];
    /* 0x7C */ u32 flags;
    /* 0x80 */ u8 pad80[0x48];
} SubmarTorpedoSnd;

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

extern SubmarTorpedoSnd g_SubmarTorpedoes[32];
extern SubmarPlayerSnd g_SubmarPlayer;
extern s32 g_SubmarSinCos[4096];
extern SubmarSoundCmd g_SubmarSoundCmd;

void SubmarSubmitSound(void);

#ifdef RETAIL_JP
#define SUB_SND_RANGE 320
#define SUB_SND_FLAG_ENEMY_TORP 0x800
#define SUB_SND_FLAG_NEAR_TORP 0x200
#define SUB_SND_VOL_DIV 4
#define SUB_SND_PARAM1 2
#else
#define SUB_SND_RANGE 256
#define SUB_SND_FLAG_ENEMY_TORP 0x8000
#define SUB_SND_FLAG_NEAR_TORP 0x2000
#define SUB_SND_VOL_DIV 2
#define SUB_SND_PARAM1 4
#endif

void SubmarUpdateTorpedoSound(void) {
    s32 i;
    s32 count;
    s32 panSum;
    s32 volSum;
    s32 weight;
    s32 dot;
    s32 pan;
    SubmarTorpedoSnd* torp;
    SubmarPlayerSnd* player;

    count = 0;
    volSum = 0;
    panSum = 0;
    i = 0;
    player = &g_SubmarPlayer;
    torp = g_SubmarTorpedoes;
    for (; i < 32; i++, torp++) {
        if (torp->flags & 6) {
            if (torp >= &g_SubmarTorpedoes[16]) {
                player->soundFlags |= SUB_SND_FLAG_ENEMY_TORP;
            }
            weight = torp->dist;
            weight = SUB_SND_RANGE - weight;
            if (weight >= 0) {
                dot = torp->fwdDot;
                count++;
                if (dot < -2048 && (torp->flags & 2)) {
                    player->soundFlags |= SUB_SND_FLAG_NEAR_TORP;
                }
                if (dot < 0) {
                    dot = -dot;
                }
                dot /= 4;
                pan = g_SubmarSinCos[dot & 0xFFF];
                pan >>= 17;
                if (torp->sideDot < 0) {
                    pan = -pan;
                }
                panSum += pan * weight;
                volSum += weight * weight;
            }
        }
    }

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
        if (volSum >= 128) {
            volSum = 127;
        }
        if (volSum == 0) {
            volSum = 1;
        }
        g_SubmarSoundCmd.cmd = 0xA6;
        g_SubmarSoundCmd.param1 = SUB_SND_PARAM1;
        g_SubmarSoundCmd.param2 = volSum;
        SubmarSubmitSound();
        panSum += 64;
        g_SubmarSoundCmd.cmd = 0xAE;
        g_SubmarSoundCmd.param1 = SUB_SND_PARAM1;
        g_SubmarSoundCmd.param2 = panSum;
    } else {
        g_SubmarSoundCmd.cmd = 0xA6;
        g_SubmarSoundCmd.param1 = 8;
        g_SubmarSoundCmd.param2 = 1;
        SubmarSubmitSound();
        g_SubmarSoundCmd.cmd = 0xAE;
        g_SubmarSoundCmd.param1 = 2;
        g_SubmarSoundCmd.param2 = 64;
    }
    SubmarSubmitSound();
}
