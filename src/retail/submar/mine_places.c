//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include "submar.h"

// Lists the places of the mines of the map for SubDrawMines.
void SubInitMinePrims(s32 count) {
    s32 i;
    s32 found;

    for (i = 0, found = 0; i < SUB_MAP_CELLS; i++) {
        SubMapCell* cell = &g_SubMapCells[i];
        SVECTOR* place = &g_SubMinePlaces[found];

        if (cell->flags & SUB_CELL_MINE) {
            place->vx = i % SUB_MAP_SIDE * SUB_CELL_SIZE - 0x7E0;
            place->vy = cell->mineY - 32;
            place->vz = 0x7E0 - i / SUB_MAP_SIDE * SUB_CELL_SIZE;
            place->pad = i;
            found++;
            if (count < found) {
                break;
            }
        }
    }
}
