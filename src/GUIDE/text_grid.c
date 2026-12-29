//! PSYQ=4.0 G=8 COMM=true O=2 CC1=2.6.3
#include "window.h"

extern u16 g_DefaultTextPalette[];

void GuideInitTextGrid(GuideListCursor* grid, GuideListOps* ops) {
    if (!grid->palette) {
        grid->palette = g_DefaultTextPalette;
    }
    grid->scrollStep = 0;
    grid->scrollY = 0;
    grid->scrollDelay = 0;
    grid->scrollTimer = 0;
    grid->scrollCount = 1;
    grid->ops = ops;
}

void GuideClearTextGrid(GuideListCursor* grid) {
    RECT rect;
    s32 count, i;

    rect.x = grid->textureX;
    rect.y = grid->textureY;
    rect.w = grid->columns * 2;
    rect.h = grid->rows * grid->ops->cellHeight;
    ClearImage(&rect, 0, 0, 0);
    DrawSync(0);
    count = grid->columns * grid->rows;
    grid->topRow = 0;
    grid->firstRow = 0;
    grid->column = grid->lastRow = 0;
    if (grid->characters) {
        for (i = 0; i < count; i++) {
            grid->characters[i] = 0;
        }
    }
    if (grid->colors) {
        for (i = 0; i < count; i++) {
            grid->colors[i] = 0;
        }
    }
    if (grid->styles) {
        for (i = 0; i < count; i++) {
            grid->styles[i] = 0;
        }
    }
    if (grid->offsets) {
        for (i = 0; i < count; i++) {
            grid->offsets[i] = 0;
        }
    }
}

void GuideSetGridTexture(GuideListCursor* grid, s32 x, s32 y, s32 clutX, s32 clutY) {
    RECT rect;

    grid->textureX = x;
    grid->textureY = y;
    grid->clutX = clutX;
    grid->clutY = clutY;
    grid->foreground = 15;
    grid->background = 0;
    grid->style = 0;
    grid->glyphX = grid->glyphY = 0;
    setRECT(&rect, grid->clutX, grid->clutY, 16, 1);
    LoadImage(&rect, grid->palette);
    DrawSync(0);
    GuideClearTextGrid(grid);
}

void GuideSetGridSize(GuideListCursor* grid, s32 x, s32 y, s32 columns, s32 rows, s32 depth) {
    grid->x = x;
    grid->y = y;
    grid->columns = columns;
    grid->rows = rows;
    grid->topRow = 0;
    grid->firstRow = 0;
    grid->column = grid->lastRow = 0;
    grid->depth = depth;
}

void GuideSetGridBuffers(GuideListCursor* grid, u32 flags, u8* data) {
    // Each enabled attribute takes one byte per cell in the same allocation.
    grid->characters = grid->colors = grid->styles = grid->offsets = NULL;
    if (flags & 4) {
        grid->characters = data;
        data += grid->rows * grid->columns;
    }
    if (flags & 8) {
        grid->colors = data;
        data += grid->rows * grid->columns;
    }
    if (flags & 16) {
        grid->styles = data;
        data += grid->rows * grid->columns;
    }
    if (flags & 32) {
        grid->offsets = data;
    }
}

void GuideScrollTextGrid(GuideListCursor* grid) {
    RECT rect;
    s32 start, i;

    rect.x = grid->textureX;
    rect.y = grid->textureY + grid->topRow * grid->ops->cellHeight;
    rect.w = grid->columns * 2;
    rect.h = grid->ops->cellHeight;
    ClearImage(&rect, 0, 0, 0);
    DrawSync(0);
    start = grid->topRow * grid->columns;
    if (grid->characters) {
        for (i = 0; i < grid->columns; i++) {
            grid->characters[start + i] = 0;
        }
    }
    if (grid->colors) {
        for (i = 0; i < grid->columns; i++) {
            grid->colors[start + i] = 0;
        }
    }
    if (grid->styles) {
        for (i = 0; i < grid->columns; i++) {
            grid->styles[start + i] = 0;
        }
    }
    if (grid->offsets) {
        for (i = 0; i < grid->columns; i++) {
            grid->offsets[start + i] = 0;
        }
    }
    // Reuse the cleared row at the bottom of the circular buffer.
    grid->topRow = (grid->topRow + 1) % grid->rows;
    grid->column = 0;
    grid->firstRow++;
}

void GuideMoveGridPen(GuideListCursor* grid, s32 column, s32 row) {
    grid->column = column;
    grid->lastRow = row;
}
