//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include <common.h>

typedef struct {
    /* 0x00 */ u8 pad00[0x0A];
    /* 0x0A */ u16 flags;
    /* 0x0C */ u16 mineY;
    /* 0x0E */ u16 floorY;
} SubmarGridCell;

extern s32 g_SubmarMaxDepth;
extern s32 g_SubmarPlayerGrid;
extern SubmarGridCell g_SubmarGrid[4096];

s32 rand(void);

void SubmarPlaceMines(s16 count) {
    s32 minDepth;
    s32 pz;
    s32 px;
    s32 i;
    s32 placed;
    s32 cz;
    s32 cx;
    s32 y;
    SubmarGridCell* cell;

    minDepth = g_SubmarMaxDepth / 4096;
    pz = g_SubmarPlayerGrid / 64;
    px = g_SubmarPlayerGrid % 64;

    if (count > 500) {
        count = 500;
    }

    while (count > 0) {
        placed = 0;
        for (i = 0; i < 4096; i++) {
            cell = &g_SubmarGrid[i];
            if (cell->flags & 0x2000) {
                continue;
            }
            placed = 1;
            cz = i / 64 - pz;
            cx = i % 64 - px;
            if ((u32)(cz + 2) < 5 && (u32)(cx + 2) < 5) {
                continue;
            }
            if (minDepth >= cell->floorY) {
                continue;
            }
            if ((s16)rand() >= 127) {
                continue;
            }
            cell->flags = 0x2000;
            y = 1024 - (((rand() * 8) / 32767) << 6);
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
