//! PSYQ=3.3
#include "condor.h"

#define CONDOR_MAP_DEPTH 0xFFF // behind everything

// Exact with the marked condition. Certain: the original computes something with ~0xF there whose result is not used
// (it keeps the mask in a register and reads the camera again). What it compares and sets is a guess.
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
    top = camY & ~0xF;
    if ((g_CondorCamY & ~0xF) != top) {
        camY = g_CondorCamY;
    }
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
