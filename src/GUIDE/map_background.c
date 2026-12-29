//! PSYQ=4.0 G=8 COMM=true O=2 CC1=2.6.3
#include "background.h"

extern u8 g_AlternateBody[];
extern GsBG g_MapBackground;
extern GsMAP g_MapGrid;

void GuideInitMapBackground(void) {
    u8* data;
    u8* header;
    u8* cursor;
    u16* count;
    u16* columns;

    // Workaround: this speculative check compiles away. Removing it folds the
    // five-byte advance from the last tag byte into the initial address.
    cursor = g_AlternateBody + 0x5E003;
    if (cursor && (s32)cursor < 0) {
        header = cursor + 1;
    }
    data = cursor + 5;
    cursor = data;

    // The four map dimensions precede the 0x1800-byte index buffer.
    header = cursor - 0x1800 - 4;
    count = &g_MapGrid.ncellw;
    columns = count;
    count = &g_MapGrid.ncellh;
    *columns = *header++;
    *count = *header++;
    g_MapGrid.cellw = *header++;
    g_MapGrid.cellh = *header++;
    g_MapGrid.base = (GsCELL*)cursor;
    data = header;
    g_MapGrid.index = (u16*)data;

    g_MapBackground.x = 0;
    g_MapBackground.y = 0;
    g_MapBackground.scrolly = 0;
    g_MapBackground.scrollx = 0;
    g_MapBackground.attribute = 0x08000000;
    g_MapBackground.r = g_MapBackground.g = g_MapBackground.b = 128;
    g_MapBackground.map = &g_MapGrid;
    g_MapBackground.mx = 256;
    g_MapBackground.my = 120;
    g_MapBackground.scalex = g_MapBackground.scaley = 4096;
    g_MapBackground.w = 512;
    g_MapBackground.rotate = 0;
    g_MapBackground.h = 240;
}
