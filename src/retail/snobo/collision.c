//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include <game.h>
#include <akao.h>
#include "rider.h"

extern u8 g_SnowCollisionTable[];
extern s16 g_SnowPolyIdx;
extern s16 g_SnowSlideSounds[]; // by state
extern s16 g_SnowSlideSound;
extern s16 g_SnowSlideVolume;

void SnowPlaySfx(s32 channel, s32 sound, s32 volume);

void SnowHandleCollision(SnowRider* rider, s32 impact) {
    s32 idx;
    u16 nextState;

    idx = rider->state.bytes[0] * 9;
    if (rider->speed > 512) {
        idx++;
    }
    if (rider->speed > 1280) {
        idx++;
    }
    if (impact > 512) {
        idx += 3;
    }
    if (impact > 1024) {
        idx += 3;
    }

    nextState = g_SnowCollisionTable[idx];
    switch (nextState) {
    case 0xFF:
        break;
    case 0xFE:
        SnowPlaySfx(3, 0x135, 0);
        rider->velocityX -= rider->velocityX >> 2;
        rider->velocityZ -= rider->velocityZ >> 2;
        break;
    case 8:
        if ((s16)(g_SnowPolyIdx % 12) >= 7) {
            nextState++;
        }
        /* fallthrough */
    default:
        SnowPlaySfx(3, 0xEF, 0);
        rider->state.value = nextState;
        break;
    }
}

void SnowUpdateSlideSfx(SnowRider* rider) {
    s16 sfx;
    s16 vol;

    if (rider->airborneTicks < 9) {
        sfx = g_SnowSlideSounds[rider->state.bytes[0]];
        if (g_SnowSlideSounds[rider->state.bytes[0]] == 0xED && (g_SnowSurfaceType & 4)) {
            sfx = 0x105;
        }
    } else {
        sfx = 0;
    }

    if (sfx != g_SnowSlideSound) {
        g_SnowSlideSound = sfx;
        if (sfx == 0) {
            g_AkaoCmd.opcode = AKAO_SLIDE_VOL_BALANCE_SLOT2;
            g_SnowSlideVolume = 0;
            g_AkaoCmd.params[0] = 1;
            g_AkaoCmd.params[1] = 0;
        } else {
            g_AkaoCmd.opcode = AKAO_PLAY_SLOT2;
            g_AkaoCmd.params[0] = 0x40;
            g_AkaoCmd.params[1] = sfx;
        }
        AkaoExec();
    }

    if (sfx != 0) {
        vol = rider->speed >> 3;
        if (vol >= 128) {
            vol = 127;
        }
        if (vol != g_SnowSlideVolume) {
#ifdef SNOW_SECOND_COURSE
            g_AkaoCmd.opcode = AKAO_SET_VOL_BALANCE_SLOT2;
            g_SnowSlideVolume = vol;
#else
            g_SnowSlideVolume = vol;
            g_AkaoCmd.opcode = AKAO_SET_VOL_BALANCE_SLOT2;
#endif
            g_AkaoCmd.params[0] = vol;
            AkaoExec();
        }
    }
}
