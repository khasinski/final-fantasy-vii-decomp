//! PSYQ=3.3

#include <common.h>
#include <libgpu.h>

typedef struct {
    /* 0x0000 */ u8 pad0000[0x4068];
    /* 0x4068 */ u32 otFlash;
    /* 0x406C */ u8 pad406C[0x2584];
    /* 0x65F0 */ DR_MODE drMode;
    /* 0x65FC */ u8 pad65FC[0x3A0];
    /* 0x699C */ TILE tile;
} CondorDb;

extern s16 g_CondorFlashTimer;
extern CondorDb* g_CondorDb;
extern s32 g_CondorMode;
extern u16 g_CondorFlashY;

void CondorDrawFlashOverlay(void) {
    if (g_CondorFlashTimer != 0) {
        g_CondorFlashTimer -= 2;
        g_CondorDb->tile.x0 = -0x60;
        g_CondorDb->tile.w = 0x200;
        if (g_CondorMode == 1) {
            g_CondorDb->tile.y0 = g_CondorDb->tile.h = 0x116;
        } else {
            g_CondorDb->tile.y0 = g_CondorDb->tile.h = g_CondorFlashY - 0x18A;
        }
        g_CondorDb->tile.r0 = g_CondorFlashTimer;
        g_CondorDb->tile.g0 = 0;
        g_CondorDb->tile.b0 = 0;
        AddPrim(&g_CondorDb->otFlash, &g_CondorDb->tile);
        SetDrawMode(&g_CondorDb->drMode, 0, 0, GetTPage(0, 1, 0x340, 0), NULL);
        AddPrim(&g_CondorDb->otFlash, &g_CondorDb->drMode);
    }
}
