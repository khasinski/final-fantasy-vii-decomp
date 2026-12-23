//! PSYQ=3.3 CC1=2.7.2 COMM=true FORCE_ADDR=true

#include "submar.h"

// Moves every square of the sea floor a step to its height, and counts the explosions of the mines.
void SubUpdateFloor(void) {
    u32 i;
    s32 height;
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
    up = cell - 64;
    down = cell + 64;
    for (i = 0; i < SUB_MAP_CELLS; cell++, left++, right++, down++, up++, i++) {
        height = cell->height;
        flags = cell->flags;
        goal = cell->floorY;
        if (flags & SUB_CELL_SONAR) {
            goal = cell->mineY;
        }
        if (height != goal) {
            if (height < goal) {
                if (goal - height > 2) {
                    height += 2;
                } else {
                    height++;
                }
            } else {
                diff = height - goal;
                if (diff > 4) {
                    height -= diff / 4;
                } else {
                    height--;
                }
            }
            cell->height = height;
            if (i % 64 != 0) {
                left->hRight = height;
            }
            if (i % 64 != 63) {
                right->hLeft = height;
            }
            if (i / 64 != 63) {
                down->hUp = height;
            }
            if (i / 64 != 0) {
                up->hDown = height;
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
