//! PSYQ=3.3
#include "condor.h"

#define CONDOR_MAP_DEPTH 0xFFF // behind everything

// Left, 2 lines: the original masks the camera with -16 from a register (li v1,-16; and s4,a0,v1), this has
// andi s4,a0,0xfff0. The condition below has no effect. It only stands for a block boundary of the original between
// the line of top and the line of fineY, and is not known to be in the original. Without it the difference is 6 lines.
// What the boundary explains: the second read of the camera, the empty slot after it, and the and in the slot of
// the branch on bottom. One jump is enough when what it guards sets camY, because the compiler then forgets that camY
// holds the camera. bottom, top or fineX as the condition gives the same code; camX or camY swaps two registers.
// Why the mask is open: combine turns -16 into 0xfff0 when it knows the high bits of camY. It does not when
// - camY has a second live set with unknown bits and a label stands before top too: 1096 bytes, but camY gets a1;
// - the mask is a variable set before the boundary and top stands after it: 1096 bytes, but camY gets a1;
// - a second use of -16 stands earlier in the same block, as in fineX = camX - (camX & ~0xF), but that use stays.
// In the original camY (a0) and the mask (v1) look local to the first block, so top belongs before the boundary.
// Tried without effect, with the boundary: every mix of u32, s32, u16, s16 for camY and top, mode and bottom from the
// global or from camY, casts in the mask; camY as the column variable of any of the four loops; both arms of a
// condition alike around each part of the start; a sign extended by hand as in CondorMapCoord for top, fineX, fineY.
// Without it: / 16 * 16 and % 16, clamps of camY and bottom, small helpers, a volatile camera.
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
    if (bottom) {
        camY = bottom;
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
