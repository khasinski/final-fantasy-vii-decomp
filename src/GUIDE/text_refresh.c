//! PSYQ=4.0 G=8 COMM=true O=2 CC1=2.6.3
#include "window.h"

void GuideRefreshTextGrid(GuideListCursor* grid) {
    RECT rect;
    s32 column, row, topRow, firstRow;
    s32 x, y, cell;
    s32 code;

    if (grid->characters) {
        column = grid->column;
        row = grid->lastRow;
        topRow = grid->topRow;
        firstRow = grid->firstRow;
        rect.x = grid->textureX;
        rect.y = grid->textureY;
        rect.w = grid->columns * 2;
        rect.h = grid->rows * grid->ops->cellHeight;
        ClearImage(&rect, 0, 0, 0);
        DrawSync(0);
        // The visible rows start at topRow and wrap through the backing store.
        for (y = 0; y < grid->rows; y++) {
            for (x = 0; x < grid->columns; x++) {
                cell = (y + topRow) % grid->rows * grid->columns + x;
                if (grid->characters[cell]) {
                    if (grid->colors) {
                        grid->foreground = grid->colors[cell] >> 4;
                        grid->background = grid->colors[cell] & 15;
                    }
                    if (grid->styles) {
                        grid->style = grid->styles[cell];
                    }
                    grid->topRow = topRow;
                    grid->column = x;
                    grid->lastRow = y;
                    code = grid->characters[cell];
                    GuidePutGridCharacter(grid, &grid->characters[cell]);
                    // Skip the rest of the encoded character, including both bytes after @.
                    if (GUIDE_SJIS_LEAD((u8)code) || code == '_') {
                        x++;
                    } else if (code == '@') {
                        x += 2;
                    }
                }
            }
        }
        grid->column = column;
        grid->lastRow = row;
        grid->topRow = topRow;
        grid->firstRow = firstRow;
    }
}
