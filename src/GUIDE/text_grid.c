//! PSYQ=4.0 G=8 COMM=true O=2 CC1=2.6.3
#include "window.h"

// A window of text: a texture used as a circular buffer of rows, and copies of its characters, colours and styles.

typedef struct {
    u8 unknown00[28];
    RECT* area;
} GuideUnknownArea;

extern u16 g_DefaultTextPalette[];
extern s32 g_Width;

// No caller is known.
void GuideSetUnknownArea(GuideUnknownArea* owner, s32 width, s32 height, s32 x, s32 y) {
    owner->area->x = x + width;
    owner->area->y = y + height;
    owner->area->w = width;
    owner->area->h = height;
}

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

s32 GuideGridNeedsWrap(GuideListCursor* grid, u8* text) {
    s32 length;

    if (GUIDE_SJIS_LEAD(*text) || *text == '_') {
        length = 2;
    } else if (*text == '\n') {
        length = 0;
    } else if (*text == '\r') {
        length = 1;
    } else {
        length = 1;
    }
    if (*text == '\n' || grid->column + length - 1 >= grid->columns) {
        if (grid->lastRow + 1 == grid->rows) {
            return 1;
        }
    }
    return 0;
}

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

// The rows of the circular buffer are drawn in two parts.
void GuideDrawTextGrid(GuideListCursor* grid) {
    GuideSprite sprite;
    s32 part, remaining;

    sprite.attribute = 0;
    sprite.y = grid->y - 120;
    sprite.height = (grid->rows - grid->topRow) * grid->ops->cellHeight - grid->scrollY;
    if (grid->topRow == 0 && grid->scrollCount == 0) {
        sprite.height -= grid->ops->cellHeight;
    }
    sprite.v = grid->textureY + grid->topRow * grid->ops->cellHeight + grid->scrollY;
    sprite.r = 128;
    sprite.g = 128;
    sprite.b = 128;
    for (part = 0; part < 2; part++) {
        sprite.tpage = grid->textureX / 64 + grid->textureY / 256 * 16;
        sprite.x = grid->x - g_Width / 2;
        remaining = grid->columns * 8;
        sprite.u = grid->textureX % 64 * 4;
        sprite.clutX = grid->clutX;
        sprite.clutY = grid->clutY;
        while (remaining > 0) {
            sprite.width = remaining > 256 ? 256 : remaining;
            GsSortFastSprite(&sprite, &g_OrderingTables[g_Buffer], grid->depth);
            sprite.tpage++;
            sprite.x += 256;
            sprite.u = 0;
            remaining -= 256;
        }
        if ((grid->topRow == 0 && grid->scrollY == 0) || part == 1) {
            break;
        }
        sprite.y += sprite.height;
        if (grid->topRow == 0) {
            sprite.v += sprite.height;
            sprite.height = grid->scrollY;
        } else {
            sprite.v = grid->textureY;
            sprite.height = grid->topRow * grid->ops->cellHeight % 256 + grid->scrollY;
            if (grid->scrollCount == 0) {
                sprite.height -= grid->ops->cellHeight;
            }
        }
    }
}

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

// Draws a text below the last one in the texture and shows it at once, dark unless it is chosen.
void GuidePrintGridText(GuideListCursor* grid, u8* text, s32 x, s32 y, s32 chosen) {
    GuideSprite sprite;
    s32 width, height;

    GuideDrawText(grid->penX, grid->penY, 1, 0, grid->ops->glyphHeight, grid->ops->glyphHeight,
                  grid->ops->cellWidth - grid->ops->glyphWidth, grid->ops->cellHeight - grid->ops->glyphHeight, text);
    GuideMeasureText(text, &width, &height);
    width = grid->ops->cellWidth * width;
    height = grid->ops->cellHeight * height;
    sprite.attribute = 0;
    sprite.tpage = grid->originX / 64 + grid->originY / 256 * 16;
    sprite.x = x - g_Width / 2;
    sprite.y = y - 120;
    sprite.height = height;
    sprite.u = grid->penX % 64 * 4;
    sprite.v = grid->penY % 256 + grid->scrollY;
    sprite.clutX = grid->penClutX;
    sprite.clutY = grid->penClutY;
    if (chosen == 1) {
        sprite.r = 128;
        sprite.g = 128;
        sprite.b = 128;
    } else {
        sprite.r = 64;
        sprite.g = 64;
        sprite.b = 64;
    }
    while (width > 0) {
        sprite.width = width > 256 ? 256 : width;
        GsSortFastSprite(&sprite, &g_OrderingTables[g_Buffer], 0);
        width -= 256;
        sprite.tpage++;
        sprite.x += 256;
        sprite.u = 0;
    }
    grid->penY += height;
}

s32 GuideGridColumnWidth(GuideListCursor* grid) { return grid->ops->cellWidth; }

s32 GuideGridRowHeight(GuideListCursor* grid) { return grid->ops->cellHeight; }

s32 GuideGridColumn(GuideListCursor* grid) { return grid->column; }

s32 GuideGridRow(GuideListCursor* grid) { return grid->lastRow; }

s32 GuideGridFirstRow(GuideListCursor* grid) { return grid->firstRow; }

// Returns the first cell that had the style bit 16, or -1.
s32 GuidePutGridCharacter(GuideListCursor* grid, u8* text) {
    u8 character[4];
    s32 length, i, cell;
    s32 marked;

    character[0] = text[0];
    if (GUIDE_SJIS_LEAD(*text) || *text == '_') {
        length = 2;
        character[1] = text[1];
        character[2] = 0;
    } else if (*text == '@') {
        length = 1;
        character[1] = text[1];
        character[2] = text[2];
        character[3] = 0;
    } else if (*text == '\n') {
        length = 0;
    } else {
        length = 1;
        character[1] = 0;
    }
    if (*text == '\n' || grid->column + length - 1 >= grid->columns) {
        grid->column = 0;
        grid->lastRow++;
        if (grid->lastRow == grid->rows) {
            grid->lastRow--;
            GuideScrollTextGrid(grid);
        }
    }
    if (*text != '\n') {
        GuideDrawText(grid->textureX + grid->column * 2,
                      grid->textureY + (grid->topRow + grid->lastRow) % grid->rows * grid->ops->cellHeight,
                      grid->foreground, grid->background, grid->ops->glyphHeight, grid->ops->glyphHeight,
                      grid->ops->cellWidth - grid->ops->glyphWidth, grid->ops->cellHeight - grid->ops->glyphHeight,
                      character);
    }
    cell = (grid->topRow + grid->lastRow) % grid->rows * grid->columns + grid->column;
    marked = -1;
    for (i = 0; i < length; i++) {
        if (grid->characters) {
            grid->characters[cell + i] = text[i];
        }
        if (grid->colors) {
            grid->colors[cell + i] = grid->foreground * 16 + grid->background;
        }
        if (grid->styles) {
            if (marked == -1 && grid->styles[cell + i] & 16) {
                marked = cell + i;
            }
            grid->styles[cell + i] = grid->style;
        }
        if (grid->offsets) {
            grid->offsets[cell + i] = grid->glyphY * grid->ops->cellHeight + grid->glyphX;
        }
    }
    grid->column += length;
    return marked;
}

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
