//! PSYQ=3.6 CC1=2.6.3 COMM=true
#define SNOW_SECOND_COURSE
#include <common.h>
#include <libgte.h>
#include <libgpu.h>

extern u_long* g_SnoboOt;
extern void (*g_Snow2MainState)(void);

void SnowInitSound(void);
void Snow2StartAmbience(void);
void SnowStartRun(s32 courseId, s32 segment, s32 state);
void SnoboDrawSolidOverlay(u32 color, u_long* ot);
void Snow2StateTitle(void);

void Snow2StateEnd(void) {
    SnowInitSound();
    Snow2StartAmbience();
    SnowStartRun(0, 0, 0x10);
    SnoboDrawSolidOverlay(0xFFFFFF, g_SnoboOt);
    g_Snow2MainState = Snow2StateTitle;
}
