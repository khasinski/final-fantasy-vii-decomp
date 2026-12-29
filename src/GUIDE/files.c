//! PSYQ=3.5 G=8 COMM=true O=1
#include "file.h"

char** g_FileNames;
CdlFILE* g_Files;
s32 g_FileCount;

// Only a prefix at the start of the requested name counts. The fallback always reports success.
s32 GuideFindIndexedFile(CdlFILE* file, char* name) {
    s32 i;
    for (i = 0; i < g_FileCount; i++) {
        if (strstr(name, g_FileNames[i]) == name) {
            *file = g_Files[i];
            break;
        }
    }
    if (i == g_FileCount) {
        CdSearchFile(file, name);
    }
    return 1;
}

void GuideIndexFiles(char** names, CdlFILE* files, s32 count) {
    s32 i;

    g_FileNames = names;
    g_Files = files;
    g_FileCount = count;
    for (i = 0; i < count; i++) {
        CdSearchFile(&g_Files[i], g_FileNames[i]);
    }
}
