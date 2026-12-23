//! PSYQ=3.3
#include "condor.h"

#define CONDOR_MAP_DEPTH 0xFFF // behind everything

// Left: the original reads the camera a second time and masks it with -16. The compiler does both when the
// variable of the camera is set more than once and a label with two jumps to it stands before the line of top,
// so a condition was probably there whose result is never used. What it was is not known.
// Tried without effect: other types of the locals, / 16 * 16 and % 16, the column variable for the camera as well,
// small helpers, no variables for the camera at all, a volatile camera.
// The picture of the map is 0x140 by 0x200 and has a texture page for each 0x100 of it. The page
// has 256 lines, of which the last ones are used for other things.
s32 CondorDrawMap(u_long* ot) {
    SPRT_16* tile;
    s32 mode;
    s32 bottom;
    s32 top;
    s32 fineX;
    s32 fineY;
    u32 camX;
    u32 camY;
    s32 row;
    s32 u;
    s32 v;
    s32 right;
    s32 x;
    s32 y;

    tile = g_CondorDrawBuf->tiles;
    camY = g_CondorDrawnCamY;
    camX = g_CondorDrawnCamX;
    mode = (camY >> 8) * 2;
    bottom = 0x100 - (camY & 0xF0);
    fineX = camX & 0xF;
    top = (s16)(camY & ~0xF);
    fineY = g_CondorDrawnCamY & 0xF;
    if (bottom >= 0xE0) {
        bottom = 0xE0;
    }
    bottom += top;
    for (row = top, y = -fineY; row < bottom; row += 16, y += 16) {
        v = row;
        if (row == 0x1F0) {
            v = 0x1EF;
        }
        x = -fineX;
        for (u = g_CondorDrawnCamX & 0xFF0; u < 0x100; u += 16) {
            tile->x0 = x;
            tile->u0 = u;
            tile->v0 = v;
            tile->y0 = y;
            x += 16;
            addPrim(&ot[CONDOR_MAP_DEPTH], tile);
            tile++;
        }
    }
    AddPrim(&ot[CONDOR_MAP_DEPTH], &g_CondorDrawBuf->drModes[mode++]);
    for (row = top, y = -fineY; row < bottom; row += 16, y += 16) {
        v = row;
        if (row == 0x1F0) {
            v = 0x1EF;
        }
        right = g_CondorDrawnCamX + 0x40;
        x = 0x100 - g_CondorDrawnCamX;
        for (u = 0; u < right; u += 16) {
            tile->x0 = x;
            tile->u0 = u;
            tile->v0 = v;
            tile->y0 = y;
            x += 16;
            addPrim(&ot[CONDOR_MAP_DEPTH], tile);
            tile++;
        }
    }
    AddPrim(&ot[CONDOR_MAP_DEPTH], &g_CondorDrawBuf->drModes[mode++]);
    bottom = (top & 0xF0) - 0x20;
    if (bottom > 0) {
        if (bottom >= 0xE0) {
            bottom = 0xE0;
        }
        for (row = 0, y = 0x100 - (g_CondorDrawnCamY & 0xFF); row < bottom; row += 16, y += 16) {
            v = row;
            if (row == 0x1F0) {
                v = 0x1EF;
            }
            x = -fineX;
            for (u = g_CondorDrawnCamX & 0xFF0; u < 0x100; u += 16) {
                tile->x0 = x;
                tile->u0 = u;
                tile->v0 = v;
                tile->y0 = y;
                x += 16;
                addPrim(&ot[CONDOR_MAP_DEPTH], tile);
                tile++;
            }
        }
        AddPrim(&ot[CONDOR_MAP_DEPTH], &g_CondorDrawBuf->drModes[mode++]);
        for (row = 0, y = 0x100 - (g_CondorDrawnCamY & 0xFF); row < bottom; row += 16, y += 16) {
            v = row;
            if (row == 0x1F0) {
                v = 0x1EF;
            }
            right = g_CondorDrawnCamX + 0x40;
            x = 0x100 - g_CondorDrawnCamX;
            for (u = 0; u < right; u += 16) {
                tile->x0 = x;
                tile->u0 = u;
                tile->v0 = v;
                tile->y0 = y;
                x += 16;
                addPrim(&ot[CONDOR_MAP_DEPTH], tile);
                tile++;
            }
        }
        AddPrim(&ot[CONDOR_MAP_DEPTH], &g_CondorDrawBuf->drModes[mode]);
    }
    return 1;
}
