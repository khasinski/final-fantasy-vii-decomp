//! PSYQ=4.0 CC1=2.6.3 G=8 COMM=true O=1
#include "guide.h"
#include <libetc.h>

s32 g_DiscCount;
volatile s32 g_DiscRemaining;
void* g_DiscStart;
void* g_DiscCursor;
s32 g_DiscState, g_DiscReady, g_DiscRetries, g_DiscError;
s32 g_DiscReadFrames, g_DiscWaitFrames;
extern CdlLOC g_DiscPosition;
extern char g_DiscLog[];

void puts(char* text);
void GuideInstallCdCallbacks(s32 mode);
void GuideRestoreCdCallbacks(s32 mode);
void GuideStopDisc(void);
void GuideRestartDisc(void);

void GuideBeginDisc(void) { GuideInstallCdCallbacks(1); }
void GuideEndDisc(void) { GuideRestoreCdCallbacks(1); }

s32 GuidePollDisc(s32 mode) {
    s32 remaining = g_DiscRemaining;
    s32 frames;
    s32 current;
    if (mode) {
        return remaining;
    }
    frames = 0;
    while ((current = g_DiscRemaining)) {
        if (remaining != current) {
            remaining = current;
            frames = 0;
        }
        VSync(0);
        if (++frames > 60) {
            frames = 0;
            remaining = g_DiscCount;
            GuideRestartDisc();
        }
    }
    return 0;
}

void GuideRestartDisc(void) {
    GuideFinishRead();
    GuideReadSectors(g_DiscCount, g_DiscStart);
}

void GuideReadSectors(s32 count, void* dst) {
    u8 mode;
    puts(g_DiscLog);
    GuideInstallCdCallbacks(1);
    mode = CdlModeSpeed;
    g_DiscCount = count;
    g_DiscRemaining = count;
    g_DiscStart = dst;
    g_DiscCursor = dst;
    g_DiscReady = 0;
    g_DiscRetries = 0;
    g_DiscState = 1;
    g_DiscError = 0;
    CdControlF(CdlSetmode, &mode);
    puts(g_DiscLog);
}

void GuideSetDiscPosition(CdlLOC* pos) { g_DiscPosition = *pos; }
s32 GuideReadScanlines(void) { return g_DiscReadFrames * 263; }
s32 GuideWaitScanlines(void) { return g_DiscWaitFrames * 263; }

void GuideFlushDisc(void) {
    printf("cdfulush\n");
    GuideStopDisc();
    CdFlush();
    g_DiscRemaining = 0;
}
