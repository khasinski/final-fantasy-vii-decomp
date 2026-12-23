//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include "submar.h"

// Taken for the neighbours beyond the border.
#define SUB_BORDER_Y 0x3C0

// Makes the squares of the sea floor from the heights of the file, with the heights of the neighbours.
void SubInitMapCells(void) {
    u8* src;
    SubMapCell* cell;
    s32 i;
    s32 h;
    s32 base;

    src = g_SubFloorDepths;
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
        cell->topY = h << 6;
        cell->mineY = h << 6;
        cell->flags = 0;
        cell++;
    } while (cell < &g_SubMapCells[SUB_MAP_CELLS]);

    cell = g_SubMapCells;
    for (i = 0; i < SUB_MAP_CELLS; i++, cell++) {
        if (i % SUB_MAP_SIDE != SUB_MAP_SIDE - 1) {
            cell->rightY = cell[1].topY;
        } else {
            cell->rightY = SUB_BORDER_Y;
        }
        if (i & (SUB_MAP_SIDE - 1)) {
            cell->leftY = cell[-1].topY;
        } else {
            cell->leftY = SUB_BORDER_Y;
        }
        if (i / SUB_MAP_SIDE != SUB_MAP_SIDE - 1) {
            cell->downY = cell[SUB_MAP_SIDE].topY;
        } else {
            cell->downY = SUB_BORDER_Y;
        }
        if (i / SUB_MAP_SIDE != 0) {
            cell->upY = cell[-SUB_MAP_SIDE].topY;
        } else {
            cell->upY = SUB_BORDER_Y;
        }
    }
}
