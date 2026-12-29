//! PSYQ=3.5 G=8 COMM=true O=1
#include "file.h"

s16 g_FileSource;
char* g_FileRoot;
s32 g_FileReading, g_HostHandle, g_HostOffset;
extern CdlFILE g_OpenFile;
extern CdlLOC g_FilePosition;
extern s32 g_SeekPosition;
extern char g_HostPath[];

char* strcat(char* dst, const char* src);

void GuideSetSource(s32 source, char* path) {
    GuideWaitForPadInit();
    g_FileSource = source;
    g_FileRoot = path;
    g_FileReading = 0;
    g_HostHandle = -1;
    GuideSetFileReader();
    switch (g_FileSource) {
    case FILE_HOST:
    case FILE_REOPEN:
        GuideInitHost();
        break;
    case FILE_STREAM:
        GuideBeginDisc();
        break;
    }
}

void GuideEndSource(void) {
    if (g_FileSource == FILE_STREAM) {
        GuideEndDisc();
    }
}

void GuideSuspendSource(void) {
    if (g_FileSource == FILE_STREAM) {
        GuideEndDisc();
    }
}

void GuideResumeSource(void) {
    if (g_FileSource == FILE_STREAM) {
        GuideBeginDisc();
    }
}

void GuideOpenArchive(const char* path) {
    char name[256];

    strcpy(g_HostPath, g_FileRoot);
    strcat(g_HostPath, path);
    switch (g_FileSource) {
    case FILE_HOST:
        g_HostHandle = GuideHostOpen(g_HostPath, 2, 0);
        if (g_HostHandle == -1) {
            printf("FileSystem Error! Can't Open %s.", g_HostPath);
        }
        break;
    case FILE_REOPEN:
        g_HostHandle = GuideHostOpen(g_HostPath, 2, 0);
        GuideHostClose(g_HostHandle);
        g_HostOffset = 0;
        if (g_HostHandle == -1) {
            printf("FileSystem Error! Can't Open %s.", g_HostPath);
        }
        break;
    case FILE_CD:
    case FILE_STREAM:
        strcpy(name, "\\");
        strcat(name, path);
        strcat(name, ";1");
        GuideFindIndexedFile(&g_OpenFile, name);
        CdSync(0, NULL);
        GuideSeekFile(0);
        break;
    }
}

void GuideCloseFile(void) {
    if (g_FileSource == FILE_HOST) {
        if (g_HostHandle != -1) {
            GuideHostClose(g_HostHandle);
        }
        g_HostHandle = -1;
    }
}

void GuideSeekFile(s32 offset) {
    s32 sectors = (offset + 2047) / 2048;

    g_FilePosition = g_OpenFile.pos;
    g_SeekPosition = offset;
    switch (g_FileSource) {
    case FILE_HOST:
        GuideHostSeek(g_HostHandle, sectors * 2048, 0);
        break;
    case FILE_REOPEN:
        g_HostOffset = sectors * 2048;
        break;
    case FILE_CD:
        GuideAdvancePosition(&g_FilePosition, sectors);
        CdSync(0, NULL);
        CdControl(CdlSetloc, (u8*)&g_FilePosition, NULL);
        break;
    case FILE_STREAM:
        GuideAdvancePosition(&g_FilePosition, sectors);
        GuideSetDiscPosition(&g_FilePosition);
        break;
    }
}
