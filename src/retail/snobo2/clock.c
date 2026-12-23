//! PSYQ=3.6 CC1=2.6.3 COMM=true
#define SNOW_SECOND_COURSE
#include "../snobo/region.h"
#include "../snobo/run_time.h"
#include "../snobo/snow.h"

#define SNOW_CLOCK_X -152
#define SNOW_CLOCK_Y -96

// How long a frame lasts, with a decimal digit in every four bits.
#ifdef SNOW_PAL
#define SNOW_FRAME_TIME 0x200
#else
#define SNOW_FRAME_TIME 0x167
#endif

typedef struct {
    /* 0x00 */ s16 id;
    /* 0x04 */ s32 args[5];
} SnowAkaoCommand;

extern SnowAkaoCommand g_AkaoCmd;
extern s16 g_Snow2FrameMode;
extern u8 g_Snow2BranchSet;
extern u16 g_SnowFrameCounter;
extern SnowTime g_SnowPreviousRunTime;
extern u16 g_SnowSpeedDigits;
#ifdef SNOW_PAL
extern u8 g_SnowRunEnded;
#endif

SnowTime SnowTickTimer(SnowTime time, u16 step);
u16 SnowEvalMaskTable(u16 mask);
void SnowDrawTimes(SnowTime time, s16 x, s16 y);
void SnowDrawSpeed(u16 speed, s16 x, s16 y);
void AkaoExec(void);

// Moves the clock and the speedometer and draws both.
void Snow2UpdateProps(void) {
#ifdef SNOW_PAL
    SnowTime time;

#endif
    if (g_Snow2FrameMode) {
        if (g_Snow2BranchSet) {
            g_SnowPreviousRunTime = g_SnowRunTime;
            g_SnowRunTime = SnowTickTimer(g_SnowRunTime, SNOW_FRAME_TIME);
        }
        if (g_SnowFrameCounter & 1) {
            g_SnowSpeedDigits = SnowEvalMaskTable(g_SnowRider.speed * 150 / 2048);
        }
    }
#ifdef SNOW_PAL
    time = g_SnowRunTime;
    // A frame has no thousandths here, so make some up while the clock is running.
    if (!g_SnowRunEnded) {
        time.digits.thousandths = time.digits.hundredths;
    }
    SnowDrawTimes(time, SNOW_CLOCK_X, SNOW_CLOCK_Y);
#else
    SnowDrawTimes(g_SnowRunTime, SNOW_CLOCK_X, SNOW_CLOCK_Y);
#endif
    SnowDrawSpeed(g_SnowSpeedDigits, 50, SNOW_CLOCK_Y);
}

// The faster the rider goes, the higher the wind sounds.
void Snow2UpdateWindPitch(void) {
    if (!(g_SnowFrameCounter & 0xF)) {
        g_AkaoCmd.id = 0xD0;
        g_AkaoCmd.args[0] = g_SnowRider.speed >> 5;
        AkaoExec();
    }
}
