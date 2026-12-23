//! PSYQ=3.5

#include <common.h>
#include <libgpu.h>

typedef struct {
    /* 0x00 */ u32 tag;
    /* 0x04 */ u32 rgbCode;
    /* 0x08 */ u32 xy;
    /* 0x0C */ u32 wh;
} SnoboSolidTile;

extern u8* g_SnoboPrimPtr;

void SnoboDrawSolidOverlay(u32 rgb, u32* ot) {
    SnoboSolidTile* tile;

    tile = (SnoboSolidTile*)g_SnoboPrimPtr;
    tile->tag = 0x03000000;
    tile->rgbCode = (rgb & 0xFFFFFF) | 0x61000000;
    tile->xy = 0xFF88FF60;
    tile->wh = 0x00F00140;
    AddPrim(ot, tile);
    g_SnoboPrimPtr = (u8*)(tile + 1);
}
