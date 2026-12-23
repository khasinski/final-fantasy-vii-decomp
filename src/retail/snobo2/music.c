//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include <common.h>

typedef struct {
    /* 0x00 */ s16 id;
    /* 0x04 */ s32 args[5];
} SnowAkaoCommand;

#define SNOW_BGM_BASE 0x801F8000

extern SnowAkaoCommand g_AkaoCmd;
extern s32 g_SnowAmbienceOffset;

void AkaoExec(void);

void Snow2StartFadeOut(void) {
    g_AkaoCmd.id = 0xB9;
    g_AkaoCmd.args[0] = 30;
    g_AkaoCmd.args[1] = 0;
    AkaoExec();
    g_AkaoCmd.id = 0xC1;
    g_AkaoCmd.args[0] = 30;
    g_AkaoCmd.args[1] = 0;
    AkaoExec();
}

void Snow2StartAmbience(void) {
    g_AkaoCmd.id = 0x10;
    g_AkaoCmd.args[0] = g_SnowAmbienceOffset + SNOW_BGM_BASE;
    AkaoExec();
    g_AkaoCmd.id = 0xC2;
    g_AkaoCmd.args[0] = 300;
    g_AkaoCmd.args[1] = 0;
    g_AkaoCmd.args[2] = 0x7F;
    AkaoExec();
}
