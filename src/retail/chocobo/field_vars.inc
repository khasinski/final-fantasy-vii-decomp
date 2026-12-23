#include "chocobo_retail.h"
#include <libetc.h>

#define EDITOR_ROWS 16
#define EDITOR_COUNT (4 * EDITOR_ROWS)

// No direct caller in the racing overlay. Edits the live field variables
// used for race parameters, including the player's colour and rival flags.
void ChocoboEditFieldVariables(void) {
    RECT rect;
    s32 selected;
    s32 i;

    selected = 0;
    while (1) {
        g_ChocoboCurBuf = &g_ChocoboBuffers[0];
        ClearOTagR(g_ChocoboCurBuf->ot, 1);
        VSync(3);
        setRECT(&rect, 0, 0, 320, 480);
        ClearImage(&rect, 0, 0, 0);
        SysMenuSetOtag(g_ChocoboCurBuf->ot);
        SysMenuSetPoly(g_MenuPolyBuffers);
        for (i = 0; i < EDITOR_COUNT; i++) {
            if (selected == i) {
                SysMenuDrawDigitsWithoutLeadingZeroes(
                    (selected / EDITOR_ROWS) * 32, (selected & 15) * 12 + 16,
                    Savemap.memory_bank_3[selected], 4, 2);
            } else {
                SysMenuDrawDigitsWithoutLeadingZeroes(
                    (i / EDITOR_ROWS) * 32, (i & 15) * 12 + 16, Savemap.memory_bank_3[i], 4, 7);
            }
        }
        g_ChocoboPadState.pressed = InputReadPadsRaw();
        if (g_ChocoboPadState.pressed != g_ChocoboTrackHolder.previousButtons) {
            if (g_ChocoboPadState.pressed & PAD_LEFT) {
                if (--selected < 0) {
                    selected = EDITOR_COUNT - 1;
                }
            }
            if (g_ChocoboPadState.pressed & PAD_RIGHT) {
                if (++selected >= EDITOR_COUNT) {
                    selected = 0;
                }
            }
            if (g_ChocoboPadState.pressed & PAD_CIRCLE) {
                Savemap.memory_bank_3[selected]++;
            }
            if (g_ChocoboPadState.pressed & PAD_CROSS) {
                Savemap.memory_bank_3[selected]--;
            }
            if (g_ChocoboPadState.pressed & PAD_SELECT) {
                return;
            }
        }
        g_ChocoboTrackHolder.previousButtons = g_ChocoboPadState.pressed;
        setRECT(&rect, 0, 0, 256, 256);
        SysMenuSetDrawMode(0, 1, GetTPage(0, 1, 960, 256), &rect);
        DrawOTag(g_ChocoboCurBuf->ot);
    }
}
