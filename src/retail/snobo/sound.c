//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include <game.h>
#include <akao.h>
#include "snow.h"

#ifdef SNOW_SECOND_COURSE
#define SNOW_BGM_BASE 0x801F8000
#else
#define SNOW_BGM_BASE 0x801FC000
#endif
#define SNOW_SEGMENT_QUIET 4 // the music fades away

extern s32 g_SnowBgmOffset;
#ifdef SNOW_SECOND_COURSE
extern s32 g_SnowAmbienceOffset;
#else
extern u8 g_SnowReverbFlag;
#endif

void SnowPlaySfx(s32 channel, s32 sound, s32 volume) {
    if (volume) {
        g_AkaoCmd.opcode = AKAO_SET_VOL_BALANCE_SLOT2 - 1 + channel;
        g_AkaoCmd.params[0] = volume;
        AkaoExec();
    }
    g_AkaoCmd.opcode = AKAO_PLAY_SLOT2 - 1 + channel;
    g_AkaoCmd.params[0] = AKAO_PAN_CENTER;
    g_AkaoCmd.params[1] = sound;
    AkaoExec();
}

void SnowInitSound(void) {
    g_AkaoCmd.opcode = AKAO_PLAY_MUSIC;
    g_AkaoCmd.params[0] = g_SnowBgmOffset + SNOW_BGM_BASE;
    AkaoExec();

    g_AkaoCmd.opcode = AKAO_VOLUME_SET;
    g_AkaoCmd.params[0] = 0x7F;
    AkaoExec();

    g_AkaoCmd.opcode = AKAO_SET_TEMPO_AND_PITCH;
    g_AkaoCmd.params[0] = 0;
    AkaoExec();

    g_AkaoCmd.opcode = AKAO_PLAY_FOUR_SOUNDS;
    g_AkaoCmd.params[0] = 0x40;
    g_AkaoCmd.params[1] = 0;
    g_AkaoCmd.params[2] = 0;
    g_AkaoCmd.params[3] = 0;
    g_AkaoCmd.params[4] = 0;
    AkaoExec();

    g_AkaoCmd.opcode = AKAO_SET_ALL_VOL_BALANCE;
    g_AkaoCmd.params[0] = 0x7F;
    AkaoExec();

    g_AkaoCmd.opcode = AKAO_SET_ALL_PITCH;
    g_AkaoCmd.params[0] = 0;
    AkaoExec();
}

#ifdef SNOW_SECOND_COURSE
void SnowStartFadeOut(void) {
    g_AkaoCmd.opcode = AKAO_SLIDE_ALL_VOL_BALANCE;
    g_AkaoCmd.params[0] = 30;
    g_AkaoCmd.params[1] = 0;
    AkaoExec();
    g_AkaoCmd.opcode = AKAO_VOL_SLIDE_FROM_CURR;
    g_AkaoCmd.params[0] = 30;
    g_AkaoCmd.params[1] = 0;
    AkaoExec();
}

void SnowStartAmbience(void) {
    g_AkaoCmd.opcode = AKAO_PLAY_MUSIC;
    g_AkaoCmd.params[0] = g_SnowAmbienceOffset + SNOW_BGM_BASE;
    AkaoExec();
    g_AkaoCmd.opcode = AKAO_VOL_SLIDE_BETWEEN_TARGETS;
    g_AkaoCmd.params[0] = 300;
    g_AkaoCmd.params[1] = 0;
    g_AkaoCmd.params[2] = 0x7F;
    AkaoExec();
}
#else
void SnowUpdateReverbMode(void) {
    u8 flag = g_SnowCourse->flags[g_SnowSegment] & SNOW_SEGMENT_QUIET;

    if (flag != g_SnowReverbFlag) {
        g_SnowReverbFlag = flag;
        if (flag != 0) {
            g_AkaoCmd.params[0] = 0x1E;
            g_AkaoCmd.params[1] = 1;
        } else {
            g_AkaoCmd.params[0] = 8;
            g_AkaoCmd.params[1] = 0x7F;
        }
        g_AkaoCmd.opcode = AKAO_VOL_SLIDE_FROM_CURR;
        AkaoExec();
    }
}
#endif
