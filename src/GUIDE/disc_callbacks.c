//! PSYQ=4.0 G=8 COMM=true O=1 CC1=2.6.3
#include "disc.h"
#include <kernel.h>

CdlCB g_PrevReady, g_PrevSync;
s32 g_DiscState, g_DiscRetries, g_DiscCount;
s32 g_DiscRemaining;
void* g_DiscStart;
u8* g_DiscCursor;

void GuideSendDiscCommand(s32 command, u8* arg) { CdControlF((u8)command, arg); }

void GuideInstallCdCallbacks(s32 lock) {
    CdlCB prev;
    if (lock) {
        EnterCriticalSection();
    }
    g_DiscState = DISC_IDLE;
    prev = CdReadyCallback(GuideDiscReady);
    if (prev != GuideDiscReady) {
        g_PrevReady = prev;
    }
    prev = CdSyncCallback(GuideDiscSync);
    if (prev != GuideDiscSync) {
        g_PrevSync = prev;
    }
    if (lock) {
        ExitCriticalSection();
    }
}

void GuideRestoreCdCallbacks(s32 lock) {
    g_DiscState = DISC_IDLE;
    if (lock) {
        EnterCriticalSection();
    }
    if (g_PrevReady != GuideDiscReady) {
        CdReadyCallback(g_PrevReady);
        g_PrevReady = NULL;
    }
    if (g_PrevSync != GuideDiscSync) {
        CdSyncCallback(g_PrevSync);
        g_PrevSync = NULL;
    }
    if (lock) {
        ExitCriticalSection();
    }
}

void GuideStopDisc(void) { g_DiscState = DISC_IDLE; }

void GuideRetryDisc(u8* mode) {
    CdFlush();
    g_DiscRemaining = g_DiscCount;
    g_DiscCursor = g_DiscStart;
    g_DiscRetries++;
    g_DiscState = DISC_MODE;
    GuideSendDiscCommand(CdlSetmode, mode);
}
