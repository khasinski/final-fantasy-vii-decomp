//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include <common.h>

typedef struct {
    /* 0x0 */ u16 h0;
    /* 0x2 */ u16 hDown;
    /* 0x4 */ u16 hLeft;
    /* 0x6 */ u16 hRight;
    /* 0x8 */ u16 hUp;
    /* 0xA */ u16 flags;
    /* 0xC */ u16 height;
    /* 0xE */ u16 h3;
} SubMapCell;

extern u8 g_SubHeightData[4096];
extern SubMapCell g_SubMapCells[4096];
extern s32 g_SubSeaLevel;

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
        cell->h3 = h << 6;
        cell->h0 = h << 6;
        cell->height = h << 6;
        cell->flags = 0;
        cell++;
    } while (cell < &g_SubMapCells[4096]);

    cell = g_SubMapCells;
    for (i = 0; i < 4096; i++, cell++) {
        if (i % 64 != 63) {
            cell->hRight = cell[1].h0;
        } else {
            cell->hRight = 0x3C0;
        }
        if (i & 63) {
            cell->hLeft = cell[-1].h0;
        } else {
            cell->hLeft = 0x3C0;
        }
        if (i / 64 != 63) {
            cell->hDown = cell[64].h0;
        } else {
            cell->hDown = 0x3C0;
        }
        if (i / 64 != 0) {
            cell->hUp = cell[-64].h0;
        } else {
            cell->hUp = 0x3C0;
        }
    }
}
