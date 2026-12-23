//! PSYQ=3.3
#include "condor.h"

static inline void CondorSetPanelImage(s32 id, s32 u, s32 v) {
    CondorPanel* panel;
    SPRT_16* tile0;
    SPRT_16* tile1;
    s32 row;
    s32 col;

    panel = &g_CondorPanels[id];
    tile0 = &g_CondorBuffers[0].sprites[panel->firstTile];
    tile1 = &g_CondorBuffers[1].sprites[panel->firstTile];
    for (row = 0; row < panel->h * 16; row += 16) {
        for (col = 0; col < panel->w * 16; col += 16) {
            tile0->u0 = tile1->u0 = u + col;
            tile0->v0 = tile1->v0 = v + row;
            tile0++;
            tile1++;
        }
    }
}

static inline void CondorPutPanelAt(s32 id, u16 x, u16 y) {
    u_long* ot;
    CondorPanel* panel;
    SPRT_16* tile;
    s16* offset;
    s32 row;
    s32 col;

    panel = &g_CondorPanels[id];
    ot = g_CondorDrawBuf->ot;
    offset = panel->offset;
    if (offset != NULL) {
        panel->x = x + offset[0];
        panel->y = y + offset[1];
    }
    tile = &g_CondorDrawBuf->sprites[panel->firstTile];
    for (row = 0; row < panel->h * 16; row += 16) {
        for (col = 0; col < panel->w * 16; col += 16) {
            tile->x0 = panel->x + col - g_CondorCamX;
            tile->y0 = panel->y + row - g_CondorCamY;
            addPrim(ot, tile);
            tile++;
        }
    }
    AddPrim(ot, &panel->drMode);
}

void CondorDrawPointer(s32 y) {
    u16 x;
    u16 y2;

    if ((g_CondorAnimTick >> 4) & 1) {
        CondorSetPanelImage(21, 0xF0, 0xA8);
    } else {
        CondorSetPanelImage(21, 0xF0, 0xB8);
    }
    if ((g_CondorAnimTick >> 4) & 1) {
        CondorSetPanelImage(51, 0xE0, 0xB8);
    } else {
        CondorSetPanelImage(51, 0xE0, 0xA8);
    }
    x = g_CondorCamX + 0x88;
    g_CondorPanels[21].x = x;
    y2 = y + g_CondorCamY;
    g_CondorPanels[21].y = y2;
    CondorPutPanelAt(21, x, y2);
    x = g_CondorCamX + 0x98;
    g_CondorPanels[51].x = x;
    y2 = y + g_CondorCamY;
    g_CondorPanels[51].y = y2;
    CondorPutPanelAt(51, x, y2);
}
