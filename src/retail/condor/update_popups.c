//! PSYQ=3.3

#include <common.h>
#include <libgpu.h>

typedef struct {
    /* 0x00 */ s16 timer;
    /* 0x02 */ s16 value;
    /* 0x04 */ u16 x;
    /* 0x06 */ u16 y;
} CondorPopup;

typedef struct {
    /* 0x00 */ u16 tileBase;
    /* 0x02 */ u16 w;
    /* 0x04 */ u16 h;
    /* 0x06 */ u16 x;
    /* 0x08 */ u16 y;
    /* 0x0A */ u16 pad0A;
    /* 0x0C */ void* offset;
    /* 0x10 */ DR_MODE drMode;
} CondorUiPanel;

extern CondorPopup g_CondorPopups[16];
extern CondorUiPanel g_CondorUiPanels[];

void CondorSetUiPanelClut(u16 panelId, s32 clutIdx);
void CondorDrawUiPanel(u16 panelId, u16 arg1, s32 arg2);

void CondorUpdatePopups(void) {
    s32 i;
    s16 timer;

    for (i = 0; i < 16; i++) {
        if (g_CondorPopups[i].timer != 0) {
            g_CondorPopups[i].timer++;
            timer = g_CondorPopups[i].timer & 0x7FFF;
            if (timer == 2) {
                if ((g_CondorPopups[i].timer & 0x8000) == 0) {
                    CondorSetUiPanelClut(i + 0x3B, 0);
                } else {
                    CondorSetUiPanelClut(i + 0x3B, 4);
                }
            }
            if (timer >= 0x24) {
                g_CondorPopups[i].timer = 0;
            } else {
                g_CondorUiPanels[i + 0x3B].x = g_CondorPopups[i].x;
                g_CondorUiPanels[i + 0x3B].y = g_CondorPopups[i].y - (timer >> 1);
                CondorDrawUiPanel(i + 0x3B, 0xFFFF, 0);
            }
        }
    }
}
