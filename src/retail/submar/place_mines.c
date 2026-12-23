//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include "submar.h"

// Places mines at random in the water over the floor, but not near the player.
void SubPlaceMines(s16 count) {
    s32 minDepth;
    s32 pz;
    s32 px;
    s32 i;
    s32 placed;
    s32 cz;
    s32 cx;
    s32 y;
    SubMapCell* cell;

    minDepth = g_SubMinDepth / 4096;
    pz = g_SubPlayer.cell / SUB_MAP_SIDE;
    px = g_SubPlayer.cell % SUB_MAP_SIDE;

    if (count > SUB_MINES) {
        count = SUB_MINES;
    }

    while (count > 0) {
        placed = 0;
        for (i = 0; i < SUB_MAP_CELLS; i++) {
            cell = &g_SubMapCells[i];
            if (cell->flags & SUB_CELL_MINE) {
                continue;
            }
            placed = 1;
            cz = i / SUB_MAP_SIDE - pz;
            cx = i % SUB_MAP_SIDE - px;
            if ((u32)(cz + 2) < 5 && (u32)(cx + 2) < 5) {
                continue;
            }
            if (minDepth >= cell->floorY) {
                continue;
            }
            // One square of 256 gets a mine in each round.
            if ((s16)rand() >= 127) {
                continue;
            }
            cell->flags = SUB_CELL_MINE;
            y = SUB_SEA_DEPTH - (((rand() * 8) / 32767) << 6);
            if (y < 0) {
                y = 0;
            }
            if (cell->floorY < y) {
                y = cell->floorY;
            }
            cell->mineY = y;
            if (--count <= 0) {
                break;
            }
        }
        if (placed == 0) {
            break;
        }
    }
}
