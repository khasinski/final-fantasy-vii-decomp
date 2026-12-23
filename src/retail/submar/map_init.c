//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include "submar.h"

// Taken for the neighbours beyond the border.
#define SUB_BORDER_HEIGHT 0x3C0

// Makes the squares of the sea floor from the heights of the file, with the heights of the neighbours.
void SubInitMapCells(void) {
    u8* src;
    SubMapCell* cell;
    s32 i;
    s32 h;
    s32 base;

    src = g_SubHeightData;
    cell = g_SubMapCells;
    base = g_SubSeaLevel - 48;
    do {
        h = *src++ + base;
        if (h < 0) {
            h = 0;
        }
        if (h > 16) {
            h = 16;
        }
        cell->floorY = h << 6;
        cell->height = h << 6;
        cell->mineY = h << 6;
        cell->flags = 0;
        cell++;
    } while (cell < &g_SubMapCells[SUB_MAP_CELLS]);

    cell = g_SubMapCells;
    for (i = 0; i < SUB_MAP_CELLS; i++, cell++) {
        if (i % SUB_MAP_SIDE != SUB_MAP_SIDE - 1) {
            cell->hRight = cell[1].height;
        } else {
            cell->hRight = SUB_BORDER_HEIGHT;
        }
        if (i & (SUB_MAP_SIDE - 1)) {
            cell->hLeft = cell[-1].height;
        } else {
            cell->hLeft = SUB_BORDER_HEIGHT;
        }
        if (i / SUB_MAP_SIDE != SUB_MAP_SIDE - 1) {
            cell->hDown = cell[SUB_MAP_SIDE].height;
        } else {
            cell->hDown = SUB_BORDER_HEIGHT;
        }
        if (i / SUB_MAP_SIDE != 0) {
            cell->hUp = cell[-SUB_MAP_SIDE].height;
        } else {
            cell->hUp = SUB_BORDER_HEIGHT;
        }
    }
}
