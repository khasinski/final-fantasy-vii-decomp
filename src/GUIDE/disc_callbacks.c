//! PSYQ=4.0 G=8 COMM=true O=1 CC1=2.6.3
#include "guide.h"
#include <kernel.h>

CdlCB g_PrevReady, g_PrevSync;
s32 g_DiscState, g_DiscRetries, g_DiscCount;
volatile s32 g_DiscRemaining;
void* g_DiscStart;
void* g_DiscCursor;

void GuideDiscReady(u8 status, u8* result);
void GuideDiscSync(u8 status, u8* result);

void GuideSendDiscCommand(u8 command, u8* arg) { CdControlF(command, arg); }

void GuideInstallCdCallbacks(s32 lock) {
    CdlCB prev;
    if (lock) {
        EnterCriticalSection();
    }
    g_DiscState = -1;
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
    g_DiscState = -1;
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

void GuideStopDisc(void) { g_DiscState = -1; }

void GuideRetryDisc(u8* mode) {
    CdFlush();
    g_DiscRemaining = g_DiscCount;
    g_DiscCursor = g_DiscStart;
    g_DiscRetries++;
    g_DiscState = 1;
    GuideSendDiscCommand(CdlSetmode, mode);
}
