//! PSYQ=3.5 G=8 COMM=true O=1
#include "file.h"
#include <libetc.h>

s16 g_FileSource;
s32 g_FileReading, g_HostHandle, g_HostOffset;
s32 g_ReadSectors;
void* g_ReadDestination;
s32 (*g_StreamBlocks)(s32 file, void* dst, u32 size);
extern CdlLOC g_FilePosition;
extern char g_HostPath[];

s32 GuideWaitRead(s32 mode) {
    s32 remaining;

    if (!mode && g_FileSource == FILE_CD) {
        while (CdReadSync(0, NULL) == -1) {
            printf("Read Error!\n");
            CdSync(0, NULL);
            CdControl(CdlSetloc, (u8*)&g_FilePosition, NULL);
            CdRead(g_ReadSectors, g_ReadDestination, CdlModeSpeed);
            VSync(0);
        }
    }
    switch (g_FileSource) {
    case FILE_HOST:
        if (g_FileReading) {
            g_StreamBlocks(g_HostHandle, g_ReadDestination, g_ReadSectors * 2048);
        }
        g_FileReading = 0;
        remaining = 0;
        break;
    case FILE_REOPEN:
        if (g_FileReading) {
            g_HostHandle = GuideHostOpen(g_HostPath, 2, 0);
            GuideHostSeek(g_HostHandle, g_HostOffset, 0);
            g_HostOffset += g_StreamBlocks(g_HostHandle, g_ReadDestination, g_ReadSectors * 2048);
            printf("[[%d]]\n", g_HostOffset);
            GuideHostClose(g_HostHandle);
            g_FileReading = 0;
        }
        remaining = 0;
        break;
    case FILE_CD:
        remaining = CdReadSync(mode, NULL);
        break;
    case FILE_STREAM:
        remaining = GuidePollDisc(mode);
        break;
    }
    return remaining;
}

void GuideRestartRead(void) {
    if (g_FileSource == FILE_STREAM) {
        GuideRestartDisc();
    }
}

void GuideWaitForBytes(s32 size) {
    switch (g_FileSource) {
    case FILE_HOST:
        break;
    case FILE_CD:
        while (g_ReadSectors - CdReadSync(1, NULL) < (size + 2047) / 2048) {
            VSync(0);
        }
        break;
    case FILE_STREAM:
        while (g_ReadSectors - GuidePollDisc(1) < (size + 2047) / 2048) {
            VSync(0);
        }
        break;
    }
}
