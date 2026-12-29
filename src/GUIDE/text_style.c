//! PSYQ=4.0 G=8 COMM=true O=2 CC1=2.6.3
#include "window.h"

void GuideSetGridColors(GuideListCursor* grid, s32 foreground, s32 background) {
    if (foreground != -1) {
        grid->foreground = foreground;
    }
    if (background != -1) {
        grid->background = background;
    }
}

void GuideSetGridStyle(GuideListCursor* grid, u8 style) { grid->style = style; }

u8 GuideGridStyle(GuideListCursor* grid) { return grid->style; }

void GuideSaveGridColors(GuideListCursor* grid) {
    grid->savedForeground = grid->foreground;
    grid->savedBackground = grid->background;
}

void GuideRestoreGridColors(GuideListCursor* grid) {
    grid->foreground = grid->savedForeground;
    grid->background = grid->savedBackground;
}

void GuideResetGridPen(GuideListCursor* grid) {
    grid->penX = grid->originX;
    grid->penY = grid->originY;
}
