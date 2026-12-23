//! PSYQ=3.5

#include <common.h>
#include <libgpu.h>

typedef struct {
    /* 0x00 */ u32 tag;
    /* 0x04 */ u32 rgbCode;
    /* 0x08 */ u32 xy;
    /* 0x0C */ u32 wh;
} SnoboFadeTile;

extern u8* g_SnoboPrimPtr;

s32 SnoboGetFadeBlendMode(void);

void SnoboDrawFadeOverlay(u32 level, u32* ot) {
    SnoboFadeTile* tile;
    DR_MODE* drMode;
    u32 tpage;

    level |= (level << 16) | (level << 8);
    tile = (SnoboFadeTile*)g_SnoboPrimPtr;
    tile->tag = 0x03000000;
    tile->rgbCode = level | 0x62000000;
    tile->xy = 0xFF88FF60;
    tile->wh = 0x00F00140;
    AddPrim(ot, tile);

    drMode = (DR_MODE*)(tile + 1);
    if (SnoboGetFadeBlendMode() == 1 || SnoboGetFadeBlendMode() == 2) {
        tpage = 0x80;
    } else {
        tpage = 0x20;
    }
    SetDrawMode(drMode, 1, 0, tpage, NULL);
    AddPrim(ot, drMode);
    g_SnoboPrimPtr = (u8*)(drMode + 1);
}
