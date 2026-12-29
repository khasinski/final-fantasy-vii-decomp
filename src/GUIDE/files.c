//! PSYQ=4.0 G=8 COMM=true O=1
#include "guide.h"

char** g_FileNames;
CdlFILE* g_Files;
s32 g_FileCount;

void GuideIndexFiles(char** names, CdlFILE* files, s32 count) {
    s32 i;

    g_FileNames = names;
    g_Files = files;
    g_FileCount = count;
    for (i = 0; i < count; i++) {
        CdSearchFile(&g_Files[i], g_FileNames[i]);
    }
}
