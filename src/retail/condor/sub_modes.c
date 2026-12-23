//! PSYQ=3.3
#include "condor.h"

// What the game does while the battle stands still, and the duels.

static inline void CondorResetMapTiles(void) {
    CondorBuffer* db;
    SPRT_16* sprt;
    u16 clut;
    s32 y;
    s32 x;

    db = g_CondorDrawBuf;
    clut = GetClut(0, 0x1F0);
    sprt = db->tiles;
    for (y = 0; y < 14; y++) {
        for (x = 0; x < 21; x++) {
            sprt->clut = clut;
            sprt->b0 = 0x80;
            sprt->g0 = 0x80;
            sprt->r0 = 0x80;
            sprt++;
        }
    }
}

// Leaves the picture that covered the map. It never sets its result.
s32 CondorHandlePauseRedraw(void) {
    g_CondorPauseFlag = 1;
    if (g_CondorPadPressed & 0x100) {
        CondorPlayMenuSound(1);
        DrawSync(0);
        VSync(0);
        SetDispMask(0);

        g_CondorUploadRect.x = 0x140;
        g_CondorUploadRect.y = 0;
        g_CondorUploadRect.w = 0xA0;
        g_CondorUploadRect.h = 0xDC;
        g_CondorCamX = g_CondorSavedCamX;
        g_CondorCamY = g_CondorSavedCamY;
        LoadImage(&g_CondorUploadRect, (u32*)0x80150220);
        DrawSync(0);

        g_CondorUploadRect.x = 0;
        g_CondorUploadRect.y = 0x1F0;
        g_CondorUploadRect.w = 0x100;
        g_CondorUploadRect.h = 1;
        LoadImage(&g_CondorUploadRect, (u32*)0x80150014);
        DrawSync(0);

        g_CondorSubMode = 0;
        CondorResetMapTiles();
        CondorSwapFrame();
        CondorDrawScene();

        CondorResetMapTiles();
        CondorSwapFrame();
        CondorDrawScene();

        CondorResetMapTiles();
        CondorSwapFrame();
        CondorDrawScene();

        VSync(0);
        SetDispMask(1);
        g_CondorPauseFlag = 0;
    }
}

// Looks around the map while the game is paused. It has a result in
// its type but never sets one.
s16 CondorUpdatePause(void) {
    g_CondorPauseFlag = 1;
    if (g_CondorPadHeld & 0xF000) {
        CondorScroll(g_CondorPadHeld);
        CondorScroll(g_CondorPadHeld);
        CondorScroll(g_CondorPadHeld);
        CondorScroll(g_CondorPadHeld);
        if (g_CondorPadHeld & 0x80) {
            CondorScroll(g_CondorPadHeld);
            CondorScroll(g_CondorPadHeld);
            CondorScroll(g_CondorPadHeld);
            CondorScroll(g_CondorPadHeld);
        }
    }
    if (g_CondorPadPressed & 0x800) {
        g_AkaoCmd.opcode = 0x2B;
        g_AkaoCmd.params[0] = 0x40;
        g_AkaoCmd.params[1] = 1;
        AkaoExec();
        if (g_CondorStageId != g_CondorPauseStage) {
            g_CondorResult = 1;
            return;
        }
        g_CondorSubMode = 0;
        g_CondorPauseFlag = 0;
        g_CondorPhase = g_CondorPausePhase;
        if (g_CondorPhase == 1) {
            CondorStartPhase(1);
        } else {
            if (g_CondorBuffers[g_CondorBufIdx].tiles[0].r0 > 80) {
                g_CondorPhase = 1;
            } else {
                g_CondorPhase = 3;
            }
            CondorStartPhase(2);
        }
        CondorUpdateUnitCounts();
        CondorClearSelection();
        g_CondorFlagC = 1;
        g_CondorCursor.x = g_CondorPauseX + g_CondorCamX;
        g_CondorCursor.y = g_CondorPauseY + g_CondorCamY;
    }
}

// Asks whether to go on.
void CondorUpdateConfirmMenu(void) {
    if (g_CondorPadPressed & 0x20) {
        if (g_CondorConfirmY == 0) {
            CondorPlayMenuSound(1);
            g_CondorResult = 3;
        } else {
            CondorPlayMenuSound(4);
            CondorStartPhase(1);
            g_CondorSubMode = 0;
            g_CondorPauseFlag = 0;
            g_CondorUploadIconId = 12;
        }
    }

    if (g_CondorPadPressed & 0x40) {
        CondorPlayMenuSound(4);
        CondorStartPhase(1);
        g_CondorSubMode = 0;
        g_CondorPauseFlag = 0;
        g_CondorUploadIconId = 12;
    }

    if (g_CondorPadPressed & 0x1000) {
        CondorPlayMenuSound(1);
        g_CondorConfirmY -= 16;
        if (g_CondorConfirmY < 0) {
            g_CondorConfirmY = 16;
        }
    }

    if (g_CondorPadPressed & 0x4000) {
        CondorPlayMenuSound(1);
        g_CondorConfirmY += 16;
        if (g_CondorConfirmY > 16) {
            g_CondorConfirmY = 0;
        }
    }

    g_CondorPanels[6].y = g_CondorCamY + (s16)(g_CondorConfirmY + 76);
}

static inline void CondorSpeedUpCursor(void) {
    if (g_CondorCursorSpeed < g_CondorCursorMaxSpeed) {
        g_CondorCursorSpeed++;
    } else {
        g_CondorCursorSpeed = g_CondorCursorMaxSpeed;
    }
}

s16 CondorMoveCursorToUnit(void) {
    s32 i;

    CondorSpeedUpCursor();
    for (i = 0; i < g_CondorCursorSpeed; i++) {
        CondorStepAutoCursor();
        if (g_CondorSubMode == 0) {
            g_CondorCurUnit = g_CondorNextCurUnit;
            CondorSetupUnitUi();
            CondorDrawUnitHpText();
            if (g_CondorEndFlag == 0) {
                g_CondorCurUnit = -1;
                g_CondorFlagC = 1;
                g_CondorCurUnit = CondorFindOrderTargets(&g_CondorCursor);
                CondorRefreshUnitUi();
            } else if (g_CondorEndFlag == 1) {
                g_CondorSubMode = 5;
                g_CondorUnits[g_CondorFocusUnit].duelStep = 1;
                g_CondorUiState = 1;
            } else {
                g_CondorSubMode = 0;
                g_CondorEndFlag = 0;
                g_CondorPauseFlag = 0;
                g_CondorUiState = 2;
            }
            return 0;
        }
    }
    return 0;
}

s16 CondorMoveCursorToOrder(void) {
    s32 i;

    if (g_CondorOrderTimer != 0) {
        g_CondorPanels[10].x = -8;
        g_CondorPanels[10].y = -32 - (g_CondorOrderTimer >> 2) % 3;
    } else {
        CondorSpeedUpCursor();
        for (i = 0; i < g_CondorCursorSpeed; i++) {
            if (g_CondorOrderType == 4) {
                g_CondorSubMode = 0;
            } else {
                CondorStepAutoCursor();
            }
            if (g_CondorSubMode == 0) {
                CondorStartPhase(1);
                g_CondorPauseFlag = 0;
                g_CondorCurUnit = -1;
                g_CondorFlagC = 1;
                g_CondorCurUnit = CondorFindOrderTargets(&g_CondorCursor);
                CondorDrawUnitHpText();
                return 0;
            }
        }
    }
    return 0;
}

// The map gets light, the banner goes up and the view goes to where the units stand.
// It has a result in its type but never sets one.
s16 CondorUpdateStageIntro(void) {
    s32 i;

    g_CondorPauseFlag = 1;
    if (g_CondorIntroStep == 0) {
        if (g_CondorMapLight < 0x80) {
            for (i = 0; i < 294; i++) {
                setRGB0(&g_CondorBuffers[g_CondorBufIdx].tiles[i], g_CondorMapLight, g_CondorMapLight, g_CondorMapLight);
            }
            g_CondorMapLight += 2;
        } else {
            g_CondorMapLight = 0x80;
            if (g_CondorBuffers[0].tiles[0].clut == g_CondorBuffers[1].tiles[0].clut) {
                CondorStartPhase(1);
                g_CondorIntroStep++;
            }
        }
    } else if (g_CondorIntroStep == 1) {
        if (g_CondorBattleState == 1 || (g_CondorBannerY -= 2) == -24) {
            g_CondorIntroStep++;
        }
    } else {
        CondorMovePoint(0x4000, &g_CondorCursor);
        CondorMovePoint(0x4000, &g_CondorCursor);
        CondorMovePoint(0x4000, &g_CondorCursor);
        if (g_CondorCamY >= 0x148) {
            g_CondorSubMode = 0;
            g_CondorPauseFlag = 0;
        }
    }
}

static inline s16 CondorTryDuel(s32 index, s32 other) {
    if (CondorCanFight(&g_CondorUnits[index])) {
        return CondorDuel(index, other);
    }
    return 1;
}

void CondorUpdateSubMode(void) {
    s16 done;
    s32 i;

    switch (g_CondorSubMode) {
    case 2:
        CondorMoveCursorToUnit();
        break;
    case 3:
        CondorMoveCursorToOrder();
        break;
    case 4:
        CondorUpdateStageIntro();
        break;
    case 5: {
        s32 focus;
        s32 other;
        s32 result;

        g_CondorEndFlag = 0;
        focus = g_CondorFocusUnit;
        other = g_CondorUnits[focus].owner;
        result = CondorTryDuel(focus, other);
        if (result == 2) {
            CondorEndMeleeDuel(focus, other);
        }
        if (result == 1) {
            g_CondorSubMode = 6;
            g_CondorUnits[g_CondorUnits[g_CondorFocusUnit].owner].duelStep = 1;
        }
        break;
    }
    case 6: {
        s32 focus;
        s32 other;
        s32 result;

        focus = g_CondorFocusUnit;
        other = g_CondorUnits[focus].owner;
        if (CondorCanFight(&g_CondorUnits[focus])) {
            result = CondorDuel(other, focus);
            if (result == 2) {
                CondorEndMeleeDuel(other, focus);
            }
            if (result == 1) {
                CondorEndMeleeDuel(other, focus);
            }
        } else {
            CondorEndMeleeDuel(other, focus);
        }
        break;
    }
    case 7:
        CondorUpdatePlacement();
        break;
    case 8:
        CondorUpdateRotateAim();
        break;
    case 9:
        CondorUpdatePause();
        break;
    case 10:
        CondorUpdateConfirmMenu();
        break;
    case 11:
        done = 0;
        if (++g_CondorIntroStep > 600) {
            done = 1;
        }
        g_CondorBannerY++;
        if (g_CondorBannerY >= 64) {
            g_CondorBannerY = 64;
            if (g_CondorPadPressed & 0x60) {
                done++;
            }
        }
        if (done) {
            g_CondorResult = 4;
        }
        break;
    case 12:
        if (g_CondorIntroStep < 360) {
            g_CondorIntroStep++;
            g_CondorBannerY++;
            if (g_CondorBannerY >= 64) {
                g_CondorBannerY = 64;
            }
        } else {
            g_CondorResult = 5;
        }
        break;
    case 13:
        CondorSpeedUpCursor();
        for (i = 0; i < g_CondorCursorSpeed; i++) {
            CondorStepAutoCursor();
        }
        break;
    case 14:
        CondorHandlePauseRedraw();
        break;
    case 16:
        CondorUpdatePlaceAim();
        break;
    case 17:
        g_CondorBannerY += 4;
        if (g_CondorBannerY >= g_CondorBannerEnd) {
            g_CondorBannerY = g_CondorBannerEnd;
            g_CondorSubMode = 0;
        }
        break;
    case 1:
        g_CondorSubMode = 0;
        break;
    }
}
