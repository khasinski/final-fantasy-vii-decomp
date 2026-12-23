//! PSYQ=3.3
#include "tiles.h"

// What the game does while the battle stands still, and the duels.

// Leaves the picture that covered the map. It never sets its result.
s32 CondorUpdatePicture(void) {
    g_CondorPauseFlag = 1;
    if (g_CondorPadPressed & PADselect) {
        CondorPlayMenuSound(CONDOR_SOUND_OK);
        DrawSync(0);
        VSync(0);
        SetDispMask(0);

        g_CondorUploadRect.x = 0x140;
        g_CondorUploadRect.y = 0;
        g_CondorUploadRect.w = 0xA0;
        g_CondorUploadRect.h = 0xDC;
        g_CondorCamX = g_CondorSavedCamX;
        g_CondorCamY = g_CondorSavedCamY;
        LoadImage(&g_CondorUploadRect, (u32*)(CONDOR_SAVED_PICTURE + CONDOR_PIXELS));
        DrawSync(0);

        g_CondorUploadRect.x = 0;
        g_CondorUploadRect.y = CONDOR_MAP_CLUT_Y;
        g_CondorUploadRect.w = 0x100;
        g_CondorUploadRect.h = 1;
        LoadImage(&g_CondorUploadRect, (u32*)(CONDOR_SAVED_PICTURE + CONDOR_CLUT));
        DrawSync(0);

        g_CondorSubMode = CONDOR_MODE_BATTLE;
        CondorSetMapTiles(CONDOR_MAP_CLUT_Y, CONDOR_FULL_LIGHT);
        CondorSwapFrame();
        CondorDrawScene();

        CondorSetMapTiles(CONDOR_MAP_CLUT_Y, CONDOR_FULL_LIGHT);
        CondorSwapFrame();
        CondorDrawScene();

        CondorSetMapTiles(CONDOR_MAP_CLUT_Y, CONDOR_FULL_LIGHT);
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
    if (g_CondorPadHeld & (PADLup | PADLright | PADLdown | PADLleft)) {
        CondorScroll(g_CondorPadHeld);
        CondorScroll(g_CondorPadHeld);
        CondorScroll(g_CondorPadHeld);
        CondorScroll(g_CondorPadHeld);
        if (g_CondorPadHeld & PADRleft) {
            CondorScroll(g_CondorPadHeld);
            CondorScroll(g_CondorPadHeld);
            CondorScroll(g_CondorPadHeld);
            CondorScroll(g_CondorPadHeld);
        }
    }
    if (g_CondorPadPressed & PADstart) {
        g_AkaoCmd.opcode = CONDOR_SOUND_CHANNEL4;
        g_AkaoCmd.params[0] = CONDOR_PAN_MIDDLE;
        g_AkaoCmd.params[1] = CONDOR_SOUND_OK;
        AkaoExec();
        if (g_CondorStageId != g_CondorPauseStage) {
            g_CondorResult = CONDOR_RESTART;
            return;
        }
        g_CondorSubMode = CONDOR_MODE_BATTLE;
        g_CondorPauseFlag = 0;
        g_CondorLight = g_CondorPauseLight;
        if (g_CondorLight == CONDOR_LIGHT_FULL) {
            CondorChangeLight(CONDOR_LIGHT_FULL);
        } else {
            CondorDarkenMap();
        }
        CondorUpdateUnitCounts();
        CondorClearSelection();
        g_CondorCursorMoved = 1;
        g_CondorCursor.x = g_CondorPauseX + g_CondorCamX;
        g_CondorCursor.y = g_CondorPauseY + g_CondorCamY;
    }
}

// Asks whether to go on.
void CondorUpdateConfirmMenu(void) {
    if (g_CondorPadPressed & PADRright) {
        if (g_CondorFingerY == 0) {
            CondorPlayMenuSound(CONDOR_SOUND_OK);
            g_CondorResult = CONDOR_START_BATTLE;
        } else {
            CondorPlayMenuSound(CONDOR_SOUND_BACK);
            CondorChangeLight(CONDOR_LIGHT_FULL);
            g_CondorSubMode = CONDOR_MODE_BATTLE;
            g_CondorPauseFlag = 0;
            g_CondorUploadTextId = CONDOR_TEXT_PLACING;
        }
    }

    if (g_CondorPadPressed & PADRdown) {
        CondorPlayMenuSound(CONDOR_SOUND_BACK);
        CondorChangeLight(CONDOR_LIGHT_FULL);
        g_CondorSubMode = CONDOR_MODE_BATTLE;
        g_CondorPauseFlag = 0;
        g_CondorUploadTextId = CONDOR_TEXT_PLACING;
    }

    if (g_CondorPadPressed & PADLup) {
        CondorPlayMenuSound(CONDOR_SOUND_OK);
        g_CondorFingerY -= 16;
        if (g_CondorFingerY < 0) {
            g_CondorFingerY = 16;
        }
    }

    if (g_CondorPadPressed & PADLdown) {
        CondorPlayMenuSound(CONDOR_SOUND_OK);
        g_CondorFingerY += 16;
        if (g_CondorFingerY > 16) {
            g_CondorFingerY = 0;
        }
    }

    g_CondorPanels[CONDOR_PANEL_FINGER].y = g_CondorCamY + (s16)(g_CondorFingerY + 76);
}

static inline void CondorSpeedUpCursor(void) {
    if (g_CondorCursorSpeed < g_CondorCursorMaxSpeed) {
        g_CondorCursorSpeed++;
    } else {
        g_CondorCursorSpeed = g_CondorCursorMaxSpeed;
    }
}

// Goes on with the notice, or with the search for a unit, when the cursor has arrived.
s16 CondorMoveCursorToUnit(void) {
    s32 i;

    CondorSpeedUpCursor();
    for (i = 0; i < g_CondorCursorSpeed; i++) {
        CondorStepAutoCursor();
        if (g_CondorSubMode == CONDOR_MODE_BATTLE) {
            g_CondorCurUnit = g_CondorNextCurUnit;
            CondorSetupCommands();
            CondorDrawUnitHpText();
            if (g_CondorNotice == 0) {
                g_CondorCurUnit = -1;
                g_CondorCursorMoved = 1;
                g_CondorCurUnit = CondorFindUnitsAt(&g_CondorCursor);
                CondorOpenCommands();
            } else if (g_CondorNotice == CONDOR_NOTICE_FIGHT) {
                g_CondorSubMode = CONDOR_MODE_DUEL;
                g_CondorUnits[g_CondorFocusUnit].duelStep = CONDOR_DUEL_START;
                g_CondorUiState = CONDOR_UI_MAP;
            } else {
                g_CondorSubMode = CONDOR_MODE_BATTLE;
                g_CondorNotice = 0;
                g_CondorPauseFlag = 0;
                g_CondorUiState = CONDOR_UI_COMMANDS;
            }
            return 0;
        }
    }
    return 0;
}

// Brings the cursor back from the goal of an order.
s16 CondorMoveCursorFromGoal(void) {
    s32 i;

    if (g_CondorMessageTimer != 0) {
        g_CondorPanels[CONDOR_PANEL_ORDER_SENT].x = -8;
        g_CondorPanels[CONDOR_PANEL_ORDER_SENT].y = -32 - (g_CondorMessageTimer >> 2) % 3;
    } else {
        CondorSpeedUpCursor();
        for (i = 0; i < g_CondorCursorSpeed; i++) {
            if (g_CondorOrderType == CONDOR_ORDER_STAY) {
                g_CondorSubMode = CONDOR_MODE_BATTLE;
            } else {
                CondorStepAutoCursor();
            }
            if (g_CondorSubMode == CONDOR_MODE_BATTLE) {
                CondorChangeLight(CONDOR_LIGHT_FULL);
                g_CondorPauseFlag = 0;
                g_CondorCurUnit = -1;
                g_CondorCursorMoved = 1;
                g_CondorCurUnit = CondorFindUnitsAt(&g_CondorCursor);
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
        if (g_CondorMapLight < CONDOR_FULL_LIGHT) {
            for (i = 0; i < CONDOR_TILES; i++) {
                setRGB0(&g_CondorBuffers[g_CondorBufIdx].tiles[i], g_CondorMapLight, g_CondorMapLight,
                        g_CondorMapLight);
            }
            g_CondorMapLight += 2;
        } else {
            g_CondorMapLight = CONDOR_FULL_LIGHT;
            if (g_CondorBuffers[0].tiles[0].clut == g_CondorBuffers[1].tiles[0].clut) {
                CondorChangeLight(CONDOR_LIGHT_FULL);
                g_CondorIntroStep++;
            }
        }
    } else if (g_CondorIntroStep == 1) {
        if (g_CondorBattleState == CONDOR_BATTLE_PLACING || (g_CondorBannerY -= 2) == -24) {
            g_CondorIntroStep++;
        }
    } else {
        CondorMovePoint(PADLdown, &g_CondorCursor);
        CondorMovePoint(PADLdown, &g_CondorCursor);
        CondorMovePoint(PADLdown, &g_CondorCursor);
        if (g_CondorCamY >= 0x148) {
            g_CondorSubMode = CONDOR_MODE_BATTLE;
            g_CondorPauseFlag = 0;
        }
    }
}

static inline s16 CondorTryDuel(s32 index, s32 other) {
    if (CondorCanFight(&g_CondorUnits[index])) {
        return CondorDuel(index, other);
    }
    return CONDOR_DUEL_SURVIVED;
}

void CondorUpdateSubMode(void) {
    s16 done;
    s32 i;

    switch (g_CondorSubMode) {
    case CONDOR_MODE_TO_UNIT:
        CondorMoveCursorToUnit();
        break;
    case CONDOR_MODE_FROM_GOAL:
        CondorMoveCursorFromGoal();
        break;
    case CONDOR_MODE_INTRO:
        CondorUpdateStageIntro();
        break;
    case CONDOR_MODE_DUEL: {
        s32 focus;
        s32 other;
        s32 result;

        g_CondorNotice = 0;
        focus = g_CondorFocusUnit;
        other = g_CondorUnits[focus].owner;
        result = CondorTryDuel(focus, other);
        if (result == CONDOR_DUEL_WON) {
            CondorEndMeleeDuel(focus, other);
        }
        if (result == CONDOR_DUEL_SURVIVED) {
            g_CondorSubMode = CONDOR_MODE_DUEL_BACK;
            g_CondorUnits[g_CondorUnits[g_CondorFocusUnit].owner].duelStep = CONDOR_DUEL_START;
        }
        break;
    }
    case CONDOR_MODE_DUEL_BACK: {
        s32 focus;
        s32 other;
        s32 result;

        focus = g_CondorFocusUnit;
        other = g_CondorUnits[focus].owner;
        if (CondorCanFight(&g_CondorUnits[focus])) {
            result = CondorDuel(other, focus);
            if (result == CONDOR_DUEL_WON) {
                CondorEndMeleeDuel(other, focus);
            }
            if (result == CONDOR_DUEL_SURVIVED) {
                CondorEndMeleeDuel(other, focus);
            }
        } else {
            CondorEndMeleeDuel(other, focus);
        }
        break;
    }
    case CONDOR_MODE_RING:
        CondorUpdateRing();
        break;
    case CONDOR_MODE_PLACE:
        CondorUpdatePlaceAim();
        break;
    case CONDOR_MODE_PAUSE:
        CondorUpdatePause();
        break;
    case CONDOR_MODE_CONFIRM:
        CondorUpdateConfirmMenu();
        break;
    case CONDOR_MODE_DEFEAT:
        done = 0;
        if (++g_CondorIntroStep > 600) {
            done = 1;
        }
        g_CondorBannerY++;
        if (g_CondorBannerY >= 64) {
            g_CondorBannerY = 64;
            if (g_CondorPadPressed & (PADRright | PADRdown)) {
                done++;
            }
        }
        if (done) {
            g_CondorResult = CONDOR_END_LOST;
        }
        break;
    case CONDOR_MODE_VICTORY:
        if (g_CondorIntroStep < 360) {
            g_CondorIntroStep++;
            g_CondorBannerY++;
            if (g_CondorBannerY >= 64) {
                g_CondorBannerY = 64;
            }
        } else {
            g_CondorResult = CONDOR_END_WON;
        }
        break;
    case CONDOR_MODE_CURSOR:
        CondorSpeedUpCursor();
        for (i = 0; i < g_CondorCursorSpeed; i++) {
            CondorStepAutoCursor();
        }
        break;
    case CONDOR_MODE_PICTURE:
        CondorUpdatePicture();
        break;
    case CONDOR_MODE_TURN:
        CondorUpdateRotateAim();
        break;
    case CONDOR_MODE_NOTICE:
        g_CondorBannerY += 4;
        if (g_CondorBannerY >= g_CondorBannerEnd) {
            g_CondorBannerY = g_CondorBannerEnd;
            g_CondorSubMode = CONDOR_MODE_BATTLE;
        }
        break;
    case 1: // nothing sets it
        g_CondorSubMode = CONDOR_MODE_BATTLE;
        break;
    }
}
