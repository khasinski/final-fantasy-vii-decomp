//! PSYQ=3.3
#include "condor.h"

// What the game does while the battle stands still, and the duels.

void CondorScrollStep(u32 pad);
void CondorMovePoint(s32 pad, CondorPoint* point);
void CondorClearSelection(void);
void CondorRefreshHighlight(void);
void CondorSetupUnitUi(void);
void CondorStepAutoCursor(void);
void CondorEndMeleeDuel(s32 index, s32 other);
s16 CondorCanFight(CondorUnit* unit);
s32 CondorHandlePauseRedraw(void);
void CondorUpdateConfirmMenu(void);
void CondorUpdatePlacement(void);
void CondorUpdatePlaceAim(void);
void CondorUpdateRotateAim(void);

static inline void CondorStartPhase(s16 phase) {
    g_CondorNextPhase = phase;
    g_CondorBufDirty1 = 1;
    g_CondorBufDirty0 = 1;
}

// Looks around the map while the game is paused. It has a result in
// its type but never sets one.
s16 CondorUpdatePause(void) {
    g_CondorPauseFlag = 1;
    if (g_CondorPadHeld & 0xF000) {
        CondorScrollStep(g_CondorPadHeld);
        CondorScrollStep(g_CondorPadHeld);
        CondorScrollStep(g_CondorPadHeld);
        CondorScrollStep(g_CondorPadHeld);
        if (g_CondorPadHeld & 0x80) {
            CondorScrollStep(g_CondorPadHeld);
            CondorScrollStep(g_CondorPadHeld);
            CondorScrollStep(g_CondorPadHeld);
            CondorScrollStep(g_CondorPadHeld);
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
                CondorRefreshHighlight();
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
