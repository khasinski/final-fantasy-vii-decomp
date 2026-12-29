//! PSYQ=3.5 G=8 COMM=true O=1
#include "chunks.h"
#include <libetc.h>

s16 g_FileSource;
extern GuideChunk g_ArchiveSector[2];
void GuideFlushDisc(void);

void GuideFinishRead(void) {
    switch (g_FileSource) {
    case 0:
        break;
    case 1:
        CdFlush();
        CdGetSector(g_ArchiveSector, 512);
        VSync(0);
        VSync(0);
        break;
    case 2:
        GuideFlushDisc();
        break;
    }
}
