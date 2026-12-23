//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include <common.h>

typedef struct {
    s16 cmd;
    s16 pad;
    s32 p0;
    s32 p1;
    s32 p2;
    s32 p3;
    s32 p4;
} SnowAkaoCmd;

extern SnowAkaoCmd g_AkaoCmd;
extern u32 g_SnowBgmOffset;

void AkaoExec(void);

#ifdef SNOW_SECOND_COURSE
#define SNOW_BGM_BASE 0x801F8000
#else
#define SNOW_BGM_BASE 0x801FC000
#endif

void SnowInitSound(void) {
    g_AkaoCmd.cmd = 0x10;
    g_AkaoCmd.p0 = g_SnowBgmOffset + SNOW_BGM_BASE;
    AkaoExec();

    g_AkaoCmd.cmd = 0xC0;
    g_AkaoCmd.p0 = 0x7F;
    AkaoExec();

    g_AkaoCmd.cmd = 0xD8;
    g_AkaoCmd.p0 = 0;
    AkaoExec();

    g_AkaoCmd.cmd = 0x23;
    g_AkaoCmd.p0 = 0x40;
    g_AkaoCmd.p1 = 0;
    g_AkaoCmd.p2 = 0;
    g_AkaoCmd.p3 = 0;
    g_AkaoCmd.p4 = 0;
    AkaoExec();

    g_AkaoCmd.cmd = 0xB8;
    g_AkaoCmd.p0 = 0x7F;
    AkaoExec();

    g_AkaoCmd.cmd = 0xBC;
    g_AkaoCmd.p0 = 0;
    AkaoExec();
}
