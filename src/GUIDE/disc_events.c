//! PSYQ=4.0 G=8 COMM=true O=1
#include "disc.h"

s32 g_DiscState, g_CommandRetries;
s16 g_SeekErrors;
s32 g_SeekPosition;
s32 g_DiscReadFrames, g_DiscWaitFrames;
s32 g_DiscRemaining;
void* g_DiscStart;
u8* g_DiscCursor;
s32 (*g_ReceiveBlocks)(void* start, u8* cursor);
extern CdlLOC g_DiscPosition;

void GuideDiscReady(u8 status, u8* result) {
    s32 more;
    if (g_DiscState != DISC_READ) {
        return;
    }
    if (status != CdlDataReady) {
        if (g_DiscRemaining) {
            printf("ERR! seek = %8d:%2d\n", g_SeekPosition, g_SeekErrors++);
            GuideRetryDisc(result);
            return;
        }
    } else {
        if (!g_DiscRemaining) {
            return;
        }
        if (!g_ReceiveBlocks) {
            CdGetSector(g_DiscCursor, 512);
            g_DiscCursor += 2048;
            if (--g_DiscRemaining) {
                return;
            }
        } else {
            more = g_ReceiveBlocks(g_DiscStart, g_DiscCursor);
            if (more == -1) {
                printf("LZDEC ERR!");
                GuideRetryDisc(result);
                return;
            }
            g_DiscCursor += 2048;
            g_DiscRemaining++;
            if (more) {
                return;
            }
            g_DiscRemaining = 0;
        }
        g_DiscReadFrames = 0;
    }
    g_DiscState = DISC_PAUSE;
    GuideSendDiscCommand(CdlPause, NULL);
}

void GuideDiscSync(u8 status, u8* result) {
    u8 mode;
    if (g_DiscState == DISC_IDLE || !status) {
        return;
    }
    if (status != CdlComplete) {
        printf("not CdlComplete!\n");
    }
    if (result[0] & CdlStatError) {
        status = 0;
    }
    switch (g_DiscState) {
    case DISC_MODE:
        if (status != CdlComplete) {
            // The retry passes the stack byte as-is, without setting the speed again.
            GuideSendDiscCommand(CdlSetmode, &mode);
        } else {
            g_DiscState = DISC_SEEK;
            GuideSendDiscCommand(CdlSeekL, (u8*)&g_DiscPosition);
        }
        break;
    case DISC_SEEK: {
        s32 command;
        u8* arg;
        if (status != CdlComplete) {
            g_CommandRetries++;
            command = CdlSeekL;
            arg = (u8*)&g_DiscPosition;
        } else {
            g_DiscState = DISC_READ;
            g_DiscWaitFrames = 0;
            command = CdlReadN;
            arg = NULL;
        }
        GuideSendDiscCommand(command, arg);
        // Fall through. A failed seek sends ReadN as well and counts both retries.
    }
    case DISC_READ:
        if (status != CdlComplete) {
            g_CommandRetries++;
            GuideSendDiscCommand(CdlReadN, NULL);
        }
        break;
    case DISC_PAUSE:
        if (status != CdlComplete) {
            g_CommandRetries++;
            GuideSendDiscCommand(CdlPause, NULL);
        } else {
            GuideStopDisc();
        }
        break;
    }
}
