//! PSYQ=3.3 CC1=2.6.3
#include "escape.h"

void MagicEscapeCopyScreen(void) {
    RECT r1;
    RECT r2;

    r1.x = g_cDb->disp.disp.x;
    r2.x = r1.x + 160;
    r1.y = r2.y = g_cDb->disp.disp.y;
    r1.w = r2.w = 160;
    r1.h = r2.h = 168;

    MoveImage(&r1, 0x300, 0);
    MoveImage(&r2, 0x280, 0x100);
    DrawSync(0);
}
