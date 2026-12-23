//! PSYQ=3.3

#include <common.h>
#include <libgpu.h>

typedef struct {
    s16 x;
    s16 y;
} CondorOffset16;

typedef struct {
    /* 0x00 */ u16 tileBase;
    /* 0x02 */ u16 w;
    /* 0x04 */ u16 h;
    /* 0x06 */ u16 x;
    /* 0x08 */ u16 y;
    /* 0x0A */ u16 pad0A;
    /* 0x0C */ CondorOffset16* offset;
    /* 0x10 */ DR_MODE drMode;
} CondorUiPanel;

typedef struct {
    /* 0x0000 */ u32 ot[4096];
    /* 0x4000 */ u8 pad4000[0x70];
    /* 0x4070 */ SPRT_16 uiTiles[300];
} CondorDb;

extern CondorUiPanel g_CondorUiPanels[];
extern CondorDb* g_CondorDb;
extern u16 g_CondorCamX;
extern u16 g_CondorCamY;

void CondorDrawUiPanelXY(s16 id, s16 x, s16 y) {
    CondorUiPanel* panel;
    u32* ot;
    SPRT_16* sprt;
    s32 py;
    s32 px;

    g_CondorUiPanels[id].x = g_CondorCamX + x;
    g_CondorUiPanels[id].y = g_CondorCamY + y;

    panel = &g_CondorUiPanels[(u16)id];
    ot = &g_CondorDb->ot[28];
    {
        CondorOffset16* off = panel->offset;
        if (off != NULL) {
            panel->x += off->x;
            panel->y += off->y;
        }
    }

    sprt = &g_CondorDb->uiTiles[panel->tileBase];
    for (py = 0; py < panel->h * 16; py += 16) {
        for (px = 0; px < panel->w * 16; px += 16) {
            sprt->x0 = panel->x + px - g_CondorCamX;
            sprt->y0 = panel->y + py - g_CondorCamY;
            addPrim(ot, sprt);
            sprt++;
        }
    }

    AddPrim(ot, &panel->drMode);
}
