//! PSYQ=3.5 G=8 COMM=true O=1
#include "file.h"

extern s16 g_FileSource;
extern s32 g_HostHandle;
extern char g_HostPath[];
extern CdlFILE g_OpenFile;
s32 (*g_StreamBlocks)(s32 file, void* dst, u32 size);
s16 g_WholeFilePending = 0;
u8* g_WholeFileBuffer;

// The host path rounds the file length up and reads the destination only after seeking.
#define ReadHostFile(dst)                                  \
    {                                                      \
        s32 size = GuideHostSeek(g_HostHandle, 0, 2);      \
        size = ((size + 2047) / 2048) * 2048;              \
        GuideHostSeek(g_HostHandle, 0, 0);                 \
        g_StreamBlocks(g_HostHandle, (dst), size);         \
    }

void GuideReadWholeFile(char* path, void* dst) {
    GuideSetFileReader();
    GuideOpenArchive(path);
    if (g_FileSource == FILE_CD || g_FileSource == FILE_STREAM) {
        GuideReadFileSync(g_OpenFile.size, dst);
    } else if (g_FileSource == FILE_HOST) {
        ReadHostFile(dst);
    } else if (g_FileSource == FILE_REOPEN) {
        g_HostHandle = GuideHostOpen(g_HostPath, 2, 0);
        ReadHostFile(dst);
        GuideHostClose(g_HostHandle);
    }
    GuideCloseFile();
}

void GuideBeginWholeFile(char* path, u8* dst) {
    GuideSetFileReader();
    GuideOpenArchive(path);
    g_WholeFileBuffer = dst;
    if (g_FileSource == FILE_CD || g_FileSource == FILE_STREAM) {
        GuideReadFile(g_OpenFile.size, dst);
    }
    g_WholeFilePending = 1;
}

void GuideFinishWholeFile(s32 mode) {
    if (g_WholeFilePending) {
        if (g_FileSource == FILE_CD || g_FileSource == FILE_STREAM) {
            GuideWaitRead(0);
            g_WholeFilePending = 0;
        } else if (g_FileSource == FILE_HOST) {
            ReadHostFile(g_WholeFileBuffer);
        } else if (g_FileSource == FILE_REOPEN) {
            g_HostHandle = GuideHostOpen(g_HostPath, 2, 0);
            ReadHostFile(g_WholeFileBuffer);
            GuideHostClose(g_HostHandle);
        }
        GuideCloseFile();
    }
    GuideSetFileReader();
    g_WholeFilePending = 0;
}
