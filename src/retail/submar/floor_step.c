//! PSYQ=3.3 CC1=2.7.2 COMM=true FORCE_ADDR=true

#include "submar.h"

// Moves the columns a step: fast up to a mine that the sonar finds, then slowly back to the floor. Counts the
// explosions of the mines.
void SubUpdateColumns(void) {
    u32 i;
    s32 y;
    s32 flags;
    s32 goal;
    s32 diff;
    s32 state;
    s32 frames;
    SubMapCell* cell;
    SubMapCell* left;
    SubMapCell* right;
    SubMapCell* up;
    SubMapCell* down;

    i = 0;
    cell = g_SubMapCells;
    left = cell - 1;
    right = cell + 1;
    up = cell - SUB_MAP_SIDE;
    down = cell + SUB_MAP_SIDE;
    for (i = 0; i < SUB_MAP_CELLS; cell++, left++, right++, down++, up++, i++) {
        y = cell->topY;
        flags = cell->flags;
        goal = cell->floorY;
        if (flags & SUB_CELL_SONAR) {
            goal = cell->mineY;
        }
        if (y != goal) {
            if (y < goal) {
                if (goal - y > 2) {
                    y += 2;
                } else {
                    y++;
                }
            } else {
                diff = y - goal;
                if (diff > 4) {
                    y -= diff / 4;
                } else {
                    y--;
                }
            }
            cell->topY = y;
            if (i % SUB_MAP_SIDE != 0) {
                left->rightY = y;
            }
            if (i % SUB_MAP_SIDE != SUB_MAP_SIDE - 1) {
                right->leftY = y;
            }
            if (i / SUB_MAP_SIDE != SUB_MAP_SIDE - 1) {
                down->upY = y;
            }
            if (i / SUB_MAP_SIDE != 0) {
                up->downY = y;
            }
        } else {
            cell->flags = flags & ~SUB_CELL_SONAR;
        }
        if (cell->flags & SUB_CELL_EXPLODING) {
            frames = cell->flags & 0xFF;
            frames--;
            state = cell->flags & 0xFF00;
            if (frames < 0) {
                frames = 0;
                state = 0;
                cell->mineY = cell->floorY;
            }
            cell->flags = state | frames;
        }
    }
}
