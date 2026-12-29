//! PSYQ=3.5 G=8 COMM=true O=1
#include "guide.h"

s16 g_FileSource;
s32 g_FileReading;
s32 g_ReadSectors;
void* g_ReadDestination;

void GuideSetFileReader(void);
void GuideReadSectors(s32 count, void* dst);

void GuideReadFile(s32 size, u8* dest) {
    GuideSetFileReader();
    GuideStartRead(size, dest);
}

void GuideStartRead(s32 size, void* dst) {
    g_ReadSectors = (size + 2047) / 2048;
    g_ReadDestination = dst;
    g_FileReading = 1;
    switch (g_FileSource) {
    case 0:
        break;
    case 1:
        CdRead(g_ReadSectors, g_ReadDestination, CdlModeSpeed);
        break;
    case 2:
        GuideReadSectors(g_ReadSectors, g_ReadDestination);
        break;
    }
}

void GuideReadFileSync(s32 size, u8* dest) {
    GuideReadFile(size, dest);
    GuideWaitRead(0);
}
