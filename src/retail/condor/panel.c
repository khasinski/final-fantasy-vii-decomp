//! PSYQ=3.3
#include "condor.h"
extern s16 D_8012C4DC;

// Sets up a panel in both buffers: its size in tiles, and where they are in the texture page.
void CondorInitPanel(u16 id, u16 w, u16 h, u16 u, u16 v, u16 mode, u16 blend, u16 pageX, u16 pageY, u16 clutX,
                     u16 clutY, s16* offset) {
    CondorPanel* panel;
    u16 abr;
    u16 clut;
    s32 row;
    s32 col;

    if (blend == 0) {
        abr = 0;
    } else {
        abr = blend - 1;
    }
    panel = &g_CondorPanels[id];
    panel->w = w;
    panel->h = h;
    panel->x = 0;
    panel->y = 0;
    panel->offset = offset;
    panel->firstTile = g_CondorPanelTiles;
    if (clutY >= 256) {
        clut = GetClut(clutX - 64, clutY - 256);
    } else {
        clut = GetClut(clutX, clutY);
    }
    SetDrawMode(&panel->drMode, 0, 0, GetTPage(mode, abr, pageX, pageY), NULL);
    for (row = 0; row < panel->h; row++) {
        for (col = 0; col < panel->w; col++) {
            if (blend != 0) {
                SetSemiTrans(&g_CondorBuffers[0].sprites[g_CondorPanelTiles], 1);
                SetSemiTrans(&g_CondorBuffers[1].sprites[g_CondorPanelTiles], 1);
            }
            g_CondorBuffers[0].sprites[g_CondorPanelTiles].clut = clut;
            g_CondorBuffers[1].sprites[g_CondorPanelTiles].clut = clut;
            setUV0(&g_CondorBuffers[0].sprites[g_CondorPanelTiles], u + col * 16, v + row * 16);
            setUV0(&g_CondorBuffers[1].sprites[g_CondorPanelTiles], u + col * 16, v + row * 16);
            g_CondorPanelTiles++;
        }
    }
}

void CondorDrawPanel(u16 id, u16 x, u16 y) {
    u_long* ot;
    CondorPanel* panel;
    SPRT_16* tile;
    s16* offset;
    s32 row;
    s32 col;

    ot = g_CondorDrawBuf->ot;
    panel = &g_CondorPanels[id];
    if (x != 0xFFFF) {
        panel->x = x;
        panel->y = y;
    }
    offset = panel->offset;
    if (offset != NULL) {
        panel->x += offset[0];
        panel->y += offset[1];
    }
    tile = &g_CondorDrawBuf->sprites[panel->firstTile];
    for (row = 0; row < panel->h * 16; row += 16) {
        for (col = 0; col < panel->w * 16; col += 16, tile++) {
            tile->x0 = panel->x + col - g_CondorCamX;
            tile->y0 = panel->y + row - g_CondorCamY;
            addPrim(ot, tile);
        }
    }
    AddPrim(ot, &panel->drMode);
}

void CondorSetPanelClut(u16 id, u16 color) {
    CondorPanel* panel;
    s32 count;
    SPRT_16* tile0;
    SPRT_16* tile1;
    u16 clut;
    s32 i;

    panel = &g_CondorPanels[id];
    count = panel->w * panel->h;
    tile0 = &g_CondorBuffers[0].sprites[panel->firstTile];
    tile1 = &g_CondorBuffers[1].sprites[panel->firstTile];
    clut = GetClut(0x380, color + 240);
    for (i = 0; i < count; i++) {
        tile1->clut = clut;
        tile0->clut = clut;
        tile0++;
        tile1++;
    }
}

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

static inline void CondorPutPanel(s32 id) {
    u_long* ot;
    CondorPanel* panel;
    SPRT_16* tile;
    s16* offset;
    s32 row;
    s32 col;

    ot = g_CondorDrawBuf->ot;
    panel = &g_CondorPanels[id];
    offset = panel->offset;
    if (offset != NULL) {
        panel->x += offset[0];
        panel->y += offset[1];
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

// The banner over the battle and its shadow.
void CondorDrawBanner(s16 arg0) {
    D_8012C4DC = arg0;
    g_CondorPanels[17].x = g_CondorCamX + 0x20;
    g_CondorPanels[17].y = g_CondorCamY + g_CondorBannerY - 8;
    g_CondorPanels[18].x = g_CondorCamX + 0x20;
    g_CondorPanels[18].y = g_CondorCamY + g_CondorBannerY + 6;
    g_CondorPanels[18].w = 16;
    g_CondorPanels[17].w = 16;
    g_CondorPanels[17].h = 2;
    g_CondorPanels[18].h = 1;
    CondorSetPanelImage(17, 0, 0x88);
    CondorSetPanelImage(18, 0, 0xE0);
    CondorPutPanel(18);
    CondorPutPanel(17);
}
