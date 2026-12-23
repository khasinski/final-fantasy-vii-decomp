//! PSYQ=3.3
#include "../../../src/retail/condor/panel.h"

static inline void CondorAddOffset(u_long* ot, CondorOffset* offset) {
    SetDrawOffset(&offset->prim, offset->pos);
    AddPrim(ot, &offset->prim);
}

// What is drawn from here on moves with the map.
static inline void CondorAddMapOffset(s32 depth, s32 slot, u16 x, u16 y) {
    x = -(g_CondorDrawnCamX + x);
    g_CondorDrawBuf->offsets[slot].pos[0] = x;
    g_CondorDrawBuf->offsets[slot].pos[1] = y - g_CondorDrawnCamY + g_CondorScreenY;
    CondorAddOffset(&g_CondorDrawBuf->ot[depth], &g_CondorDrawBuf->offsets[slot]);
}

// Only the place of the shared AddPrim call at 0x19B20 differs: the original keeps the copy of the
// first panel (44), here panel 46 keeps it. The compiler joins them in this way when a branch that
// does nothing follows panel 44, or both panels 1 and 46. Plain dead stores there change nothing,
// nor do other orders of the cases, loops or inline functions around the first panel.

// Draws one frame. The things on the map are drawn around the middle of the view.
void CondorDrawScene(void) {
    CondorExplosion* explosion;
    POLY_FT4* poly;
    s16 i;

    g_CondorUnits[69].pos.vx = g_CondorUnits[69].view.vx = 0x400;
    g_CondorUnits[69].angle.vx = 0;
    g_CondorUnits[69].angle.vy = 0;
    g_CondorUnits[69].angle.vz = 0;
    g_CondorUnits[68].pos.vx = g_CondorUnits[68].view.vx = 0x400;
    g_CondorUnits[68].angle.vx = 0;
    g_CondorUnits[68].angle.vy = 0;
    g_CondorUnits[68].angle.vz = 0;
    g_CondorUnits[67].pos.vx = g_CondorUnits[67].view.vx = 0x400;
    g_CondorUnits[67].angle.vx = 0;
    g_CondorUnits[67].angle.vy = 0;
    g_CondorUnits[67].angle.vz = 0;
    if (g_CondorBufIdx == 0) {
        g_CondorScreenY = 0xF8;
    } else {
        g_CondorScreenY = 8;
    }

    g_CondorMenuPlace.x = g_CondorCursor.x;
    g_CondorMenuPlace.y = g_CondorCursor.y;
    if (g_CondorCursor.x - g_CondorCamX < 40) {
        g_CondorMenuPlace.x = g_CondorCamX + 40;
    }
    if (g_CondorMenuPlace.x - g_CondorCamX > 200) {
        g_CondorMenuPlace.x = g_CondorCamX + 200;
    }
    if (g_CondorCursor.y - g_CondorCamY >= 160) {
        g_CondorMenuPlace.y = g_CondorCursor.y - 112;
    }
    g_CondorMenuPlace.x = g_CondorCamX + 198;
    g_CondorMenuPlace.y = g_CondorCamY - 14;

    if (g_CondorWarningTimer >= 16) {
        g_CondorWarningTimer = -1;
    }
    g_CondorWarningTimer++;
    if (g_CondorMessageTimer != 0) {
        g_CondorMessageTimer--;
        CondorDrawPanel(10, CONDOR_STAY, CONDOR_STAY);
    }

    switch (g_CondorSubMode) {
    case 11:
        if (g_CondorBannerY == 64) {
            CondorDrawPointer(79);
        }
        CondorDrawBanner(g_CondorBannerY);
        break;
    case 4:
        if (g_CondorBattleState != 1) {
            CondorDrawBanner(g_CondorBannerY);
        }
        break;
    case 12:
        CondorDrawBanner(g_CondorBannerY);
        break;
    }

    if (g_CondorSubMode == 9) {
        if (g_CondorAnimTick & 0x20) {
            g_CondorPanels[44].x = g_CondorCamX + 0x88;
            g_CondorPanels[44].y = g_CondorCamY + 0x68;
            CondorDrawPanel(44, CONDOR_STAY, CONDOR_STAY);
        }
    } else {
        CondorSetPanelImage(1, 0x20, 0x30);
        switch (g_CondorUiState) {
        case 0:
            break;
        case 1:
            if (g_CondorOutcome != 0 || g_CondorSubMode == 10 || g_CondorSubMode == 14) {
                break;
            }
            if (g_CondorCurUnit != -1) {
                if (g_CondorUnits[g_CondorCurUnit].flags == 0 || g_CondorUnits[g_CondorCurUnit].deadTimer != 0) {
                    g_CondorCurUnit = -1;
                    break;
                }
                if (g_CondorEndFlag != 0) {
                    break;
                }
                if (g_CondorCurUnit >= CONDOR_ALLIES) {
                    g_CondorPanelColor = 1;
                } else {
                    g_CondorPanelColor = 0;
                }
                CondorDrawUnitPanel(-40, 16);
                CondorPlaceArrows();
            } else if (g_CondorSubMode == 5 || g_CondorSubMode == 6) {
                CondorPlaceArrows();
            } else {
                if (g_CondorCanPlace == 0) {
                    g_CondorPanels[5].offset = &g_CondorCursor.x;
                    CondorDrawPanel(5, -4, -32);
                }
                CondorDrawPanel(1, -4, -32);
            }
            break;
        case 2:
            if (g_CondorOutcome == 0) {
                if (g_CondorCurUnit >= CONDOR_ALLIES) {
                    g_CondorPanelColor = 1;
                } else {
                    g_CondorPanelColor = 0;
                }
                CondorPlaceArrows();
                CondorDrawCommands();
            }
            break;
        case 3:
            if (g_CondorSubMode != 15) {
                if (g_CondorCanPlace == 0) {
                    g_CondorPanels[5].offset = &g_CondorGoal.x;
                    CondorDrawPanel(5, -4, -32);
                }
                CondorSetPanelImage(9, 0x90, g_CondorOrderType * 16);
                CondorDrawPanel(9, 14, -32);
                CondorDrawPanel(46, -4, -32);
            } else if (g_CondorCurUnit != -1) {
                if (g_CondorCurUnit >= CONDOR_ALLIES) {
                    g_CondorPanelColor = 1;
                } else {
                    g_CondorPanelColor = 0;
                }
                CondorDrawUnitPanel(-40, 16);
                CondorPlaceArrows();
            }
            break;
        }
    }
    CondorDrawHud();
    CondorUpdatePopups();
    CondorDrawFlash();

    g_CondorDrawnCamX = g_CondorCamX;
    g_CondorDrawnCamY = g_CondorCamY;
    switch (g_CondorMode) {
    case 0:
    case 1:
        CondorDrawMap(g_CondorDrawBuf->ot);
        break;
    case 3:
        CondorDrawMap(g_CondorDrawBuf->ot);
    case 2:
        CondorDrawNavDebug(&g_CondorDrawBuf->ot[0xFFE], g_CondorBufIdx);
        break;
    }
    CondorAddMapOffset(2, 4, -0x60, 0x188);
    CondorDrawUnits(g_CondorDrawBuf->ot, g_CondorBufIdx);
    g_CondorEffectDepth = 0;
    CondorDrawEffects(g_CondorDrawBuf->ot, g_CondorBufIdx);
    g_CondorDrawBuf->offsets[0].pos[0] = 0;
    g_CondorDrawBuf->offsets[0].pos[1] = g_CondorScreenY;
    CondorAddOffset(&g_CondorDrawBuf->ot[0xFFF], &g_CondorDrawBuf->offsets[0]);
    CondorAddMapOffset(0xFFE, 1, -0x60, 0x188);
    CondorAddMapOffset(2, 2, -0x60, 0x188);
    g_CondorDrawBuf->offsets[3].pos[0] = 0;
    g_CondorDrawBuf->offsets[3].pos[1] = g_CondorScreenY;
    CondorAddOffset(&g_CondorDrawBuf->ot[0], &g_CondorDrawBuf->offsets[3]);
    g_CondorDrawBuf->offsets[5].pos[0] = 0;
    g_CondorDrawBuf->offsets[5].pos[1] = g_CondorScreenY - 8;
    CondorAddOffset(&g_CondorDrawBuf->ot[g_CondorEffectDepth + 32], &g_CondorDrawBuf->offsets[5]);
    explosion = g_CondorExplosions;
    poly = g_CondorDrawBuf->expPolys;
    for (i = 0; i < 8; explosion++, i++, poly++) {
        if (explosion->step != 0xFF) {
            if (explosion->unitClass == 7) {
                CondorDrawSmoke(poly, explosion);
            } else {
                CondorDrawExplosion(poly, explosion);
            }
        }
    }
}
