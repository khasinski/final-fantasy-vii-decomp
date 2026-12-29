//! PSYQ=4.0 G=8 COMM=true O=2 CC1=2.6.3
#include "window.h"

void GuideSetGridScroll(GuideListCursor* grid, s32 step, s32 delay, s32 count) {
    if (step == 0) {
        grid->scrollStep = grid->ops->cellHeight;
    } else {
        grid->scrollStep = step;
    }
    grid->scrollCount = count;
    grid->scrollDelay = delay;
    grid->scrollTimer = 0;
}

s32 GuideUpdateGridScroll(GuideListCursor* grid) {
    if (grid->scrollStep == 0) {
        return 0;
    }
    if (grid->scrollTimer == grid->scrollDelay) {
        grid->scrollTimer = 0;
        grid->scrollY += grid->scrollStep;
        if (grid->scrollDelay == 0) {
            if (grid->scrollY > grid->ops->cellHeight) {
                grid->scrollY = 0;
                return 0;
            }
        } else if (grid->scrollY > grid->ops->cellHeight) {
            grid->scrollY = 0;
            grid->scrollTimer = grid->scrollDelay;
            return 0;
        }
    } else {
        grid->scrollTimer++;
    }
    return 1;
}
