//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include "submar.h"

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
    } while (cell < &g_SubMapCells[4096]);

    cell = g_SubMapCells;
    for (i = 0; i < 4096; i++, cell++) {
        if (i % 64 != 63) {
            cell->hRight = cell[1].height;
        } else {
            cell->hRight = 0x3C0;
        }
        if (i & 63) {
            cell->hLeft = cell[-1].height;
        } else {
            cell->hLeft = 0x3C0;
        }
        if (i / 64 != 63) {
            cell->hDown = cell[64].height;
        } else {
            cell->hDown = 0x3C0;
        }
        if (i / 64 != 0) {
            cell->hUp = cell[-64].height;
        } else {
            cell->hUp = 0x3C0;
        }
    }
}
