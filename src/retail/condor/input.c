//! PSYQ=3.3
#include "condor.h"
#include "line.h"
#include "tiles.h"


// Moves the units that were found apart, in rows of 7, until the player has chosen one.
void CondorChooseUnit(void) {
    CondorChoice* choice;
    CondorHit* hit;
    CondorUnit* unit;
    s16 half;
    s16 x;
    s16 y;
    s16 goalX;
    s16 goalY;
    s16 left;
    s16 i;

    choice = g_CondorChoices;
    hit = g_CondorHits;
    g_CondorChoiceDone = 0;
    g_CondorOrderStatus = CONDOR_ORDER_OPEN;
    g_CondorChoice = 0;
    g_CondorChoiceCount = g_CondorHitCount;
    if (g_CondorHitCount > 7) {
        half = 0x60;
        g_CondorBoxW = 0x100;
        g_CondorBoxH = g_CondorHitCount / 7 * 32 + 0x30;
    } else {
        half = g_CondorHitCount / 2 * 32;
        g_CondorBoxW = g_CondorHitCount * 32 + 0x20;
        if ((g_CondorHitCount & 1) == 0) {
            half -= 0x10;
            g_CondorBoxW = g_CondorHitCount * 32 + 0x10;
        }
        g_CondorBoxH = 0x30;
    }

    if (g_CondorUiState != CONDOR_UI_GOAL) {
        x = g_CondorCursor.x;
        y = g_CondorCursor.y;
    } else {
        x = g_CondorGoal.x;
        y = g_CondorGoal.y;
    }
    if (x - g_CondorCamX - half <= 0x40) {
        x = half + g_CondorCamX + 0x40;
    } else if (x + g_CondorBoxW - g_CondorCamX - half >= 0x110) {
        x = half + (g_CondorCamX + 0x140 - g_CondorBoxW) - 8;
    }
    goalX = x - (s16)(half + CONDOR_MIDDLE_X);
    goalY = y - (CONDOR_MIDDLE_Y - 0x10);
    g_CondorBoxX = x - half - 0x10;
    g_CondorBoxY = y - 0x10;
    left = goalX;

    for (i = 0; i < g_CondorChoiceCount; choice++, i++, hit++) {
        unit = hit->unit;
        if (unit - g_CondorUnits == g_CondorCurUnit) {
            g_CondorChoice = i;
        }
        choice->pos.x = choice->home.x = unit->view.vx;
        choice->pos.y = choice->home.y = unit->view.vy;
        choice->pos.z = choice->home.z = unit->view.vz;
        choice->unit = hit->unit;
        choice->index = unit - g_CondorUnits;
        choice->spin = unit->angle.vy;
        choice->dir = unit->dir;
        CondorStartLine(unit->pos.vx, unit->pos.vy, goalX + CONDOR_MIDDLE_X, goalY + CONDOR_MIDDLE_Y);
        choice->stepX = g_CondorLineStepX;
        choice->stepY = g_CondorLineStepY;
        choice->fracX = choice->fracY = 0;
        choice->goal.x = goalX;
        choice->goal.y = goalY;
        goalX += 32;
        unit->view.vz = g_CondorScreenDist - 80;
        unit->angle.vy = 0;
        if (i == 6 || i == 13) {
            goalX = left;
            goalY += 32;
        }
    }

    g_CondorSubMode = CONDOR_MODE_CHOICE;
    g_CondorPauseFlag = 1;
    CondorDarkenMap();
    g_CondorChoiceOldUnit = g_CondorCurUnit;
    choice = &g_CondorChoices[g_CondorChoice];
    g_CondorCurUnit = choice->unit - g_CondorUnits;
    CondorUploadName(g_CondorUnits[g_CondorCurUnit].type, g_CondorCurUnit);
    CondorDrawUnitHpText();
    while (g_CondorChoiceDone == 0) {
        CondorPollInput(&g_CondorViewMatrix, &g_CondorMapMatrix);
        CondorSwapFrame();
        CondorUpdateChoice();
        CondorUpdateUnitAnims();
        CondorDrawScene();
    }
}

// Opens the menu of commands for the current unit.
inline s32 CondorOpenCommands(void) {
    if (g_CondorBattleState == CONDOR_BATTLE_PLACING) {
        return;
    }
    if (g_CondorCurUnit == -1) {
        return 0;
    }
    CondorDrawUnitHpText();
    g_CondorUiState = CONDOR_UI_COMMANDS;
    g_CondorMenuCursor = 0;
    g_CondorMenuLeft = -8;
    g_CondorFingerX = -8;
    g_CondorMenuTop = 1;
    g_CondorFingerY = 1;
    CondorDarkenMap();
    CondorSetupCommands();
    return 0;
}

// Looks if a soldier can be placed at the cursor. The result is 0 if it can.
s32 CondorTrySpawn(void) {
    CondorPoint point;

    if (g_CondorSubMode != CONDOR_MODE_BATTLE) {
        return 1;
    }
    if (g_CondorNotice != 0 || g_CondorCurUnit != -1) {
        return 1;
    }
    if (g_CondorAllyCount < CONDOR_ALLIES) {
        if (g_CondorBattleState == CONDOR_BATTLE_PLACING) {
            if (g_CondorCursor.y >= CONDOR_PLACING_LINE_Y) {
                return 1;
            }
        } else if (g_CondorCursor.y >= g_CondorDeployLineY) {
            return 1;
        }
        point.z = -40;
        point.x = g_CondorCursor.x;
        point.y = CONDOR_MAP_HEIGHT - g_CondorCursor.y;
        if (CondorCheckPlace(0, &point) != 1) {
            g_CondorCanPlace = 1;
            return 0;
        }
    }
    return 1;
}

inline void CondorClearSelection(void) {
    g_CondorCurUnit = -1;
    g_CondorSelectionScale = 0x100;
    g_CondorSelectionAngle = 0;
}

static inline void CondorSetChannel(s32 cmd, s32 param) {
    g_AkaoCmd.opcode = cmd;
    g_CondorSoundParam1 = CONDOR_PAN_MIDDLE;
    g_CondorSoundParam2 = param;
    AkaoExec();
}

// Puts the map away and shows a picture in its place. The map turns dark while its colors are gone.
void CondorShowPicture(void) {
    u16 black[0x100];
    s16 i;

    for (i = 0; i < 0x100; i++) {
        black[i] = 0;
    }
    CondorPlayMenuSound(CONDOR_SOUND_OK);
    CondorSetChannel(CONDOR_SOUND_CHANNEL1, 0);
    CondorSetChannel(CONDOR_SOUND_CHANNEL2, 0);
    CondorSetChannel(CONDOR_SOUND_CHANNEL3, 0);

    g_CondorUploadRect.x = 0x140;
    g_CondorUploadRect.y = 0;
    g_CondorUploadRect.w = 0xA0;
    g_CondorUploadRect.h = 0xDC;
    g_CondorSavedCamX = g_CondorCamX;
    g_CondorSavedCamY = g_CondorCamY;
    StoreImage(&g_CondorUploadRect, (u_long*)(CONDOR_SAVED_PICTURE + CONDOR_PIXELS));
    DrawSync(0);
    g_CondorUploadRect.x = 0;
    g_CondorUploadRect.y = CONDOR_MAP_CLUT_Y;
    g_CondorUploadRect.w = 0x100;
    g_CondorUploadRect.h = 1;
    StoreImage(&g_CondorUploadRect, (u_long*)(CONDOR_SAVED_PICTURE + CONDOR_CLUT));
    DrawSync(0);
    g_CondorUploadRect.x = 0;
    g_CondorUploadRect.y = CONDOR_MAP_CLUT_Y;
    g_CondorUploadRect.w = 0x100;
    g_CondorUploadRect.h = 1;
    LoadImage(&g_CondorUploadRect, (u_long*)black);
    DrawSync(0);

    CondorSetMapTiles(CONDOR_MAP_CLUT_COPY_Y, CONDOR_FULL_LIGHT);
    CondorSwapFrame();
    CondorDrawScene();
    CondorSetMapTiles(CONDOR_MAP_CLUT_COPY_Y, CONDOR_FULL_LIGHT);
    CondorSwapFrame();
    CondorDrawScene();
    CondorSetMapTiles(CONDOR_MAP_CLUT_COPY_Y, CONDOR_FULL_LIGHT);
    CondorSwapFrame();
    CondorDrawScene();
    g_CondorSubMode = CONDOR_MODE_PICTURE;
    DrawSync(0);
    VSync(0);
    SetDispMask(0);

    g_CondorCamX = 0;
    g_CondorCamY = 6;
    g_CondorUploadRect.x = 0x140;
    g_CondorUploadRect.y = 0;
    g_CondorUploadRect.w = 0xA0;
    g_CondorUploadRect.h = 0xDC;
    LoadImage(&g_CondorUploadRect, (u_long*)(CONDOR_HELP_PICTURE + CONDOR_PIXELS));
    DrawSync(0);
    g_CondorUploadRect.x = 0;
    g_CondorUploadRect.y = CONDOR_MAP_CLUT_Y;
    g_CondorUploadRect.w = 0x100;
    g_CondorUploadRect.h = 1;
    LoadImage(&g_CondorUploadRect, (u_long*)(CONDOR_HELP_PICTURE + CONDOR_CLUT));
    DrawSync(0);
    CondorSetMapTiles(CONDOR_MAP_CLUT_Y, 0xA0);
    CondorSwapFrame();
    CondorDrawScene();
    CondorSetMapTiles(CONDOR_MAP_CLUT_Y, 0xA0);
    CondorSwapFrame();
    CondorDrawScene();
    CondorSetMapTiles(CONDOR_MAP_CLUT_Y, 0xA0);
    CondorSwapFrame();
    CondorDrawScene();
    VSync(0);
    SetDispMask(1);
}

static inline void CondorStopSounds(void) {
    CondorSetChannel(CONDOR_SOUND_CHANNEL1, 0);
    CondorSetChannel(CONDOR_SOUND_CHANNEL2, 0);
    CondorSetChannel(CONDOR_SOUND_CHANNEL3, 0);
}

// The cursor goes along the line by itself, faster and faster.
static inline void CondorSendCursor(void) {
    g_CondorCursorSpeed = 1;
    g_CondorCursorMaxSpeed = 16;
    g_CondorLineStepAbsX = g_CondorLineStepX;
    g_CondorLineStepAbsY = g_CondorLineStepY;
}

// The cursor moves faster while a direction is held.
static inline void CondorMoveHeldCursor(void) {
    g_CondorCursorHeld++;
    if (g_CondorCursorHeld > 16) {
        g_CondorCursorHeld = 16;
    }
    CondorMoveCursor(g_CondorPadHeld);
    if (g_CondorCursorHeld >= 3) {
        CondorMoveCursor(g_CondorPadHeld);
        if (g_CondorCursorHeld >= 4) {
            CondorMoveCursor(g_CondorPadHeld);
            CondorMoveCursor(g_CondorPadHeld);
        }
    }
}

static inline void CondorMoveByPad(void) {
    CondorMoveHeldCursor();
    if (g_CondorPadHeld & PADRleft) {
        CondorMoveHeldCursor();
    }
}

static inline void CondorSlowDown(void) {
    CondorPlayMenuSound(CONDOR_SOUND_OK);
    if (g_CondorSpeedStep >= 2) {
        g_CondorSpeedStep--;
    }
}

static inline void CondorSpeedUp(void) {
    CondorPlayMenuSound(CONDOR_SOUND_OK);
    if (g_CondorSpeedStep < 4) {
        g_CondorSpeedStep++;
    }
}

// Moves the cursor to the current unit and the camera with it. An inline function gives other code here.
#define CONDOR_SNAP_CURSOR(dir)                                                                    \
    dir = 0;                                                                                       \
    if (g_CondorUnits[g_CondorCurUnit].pos.vx < g_CondorSnapFrom.x) {                              \
        dir |= PADLleft;                                                                           \
    }                                                                                              \
    if (g_CondorUnits[g_CondorCurUnit].pos.vx > g_CondorSnapFrom.x) {                              \
        dir |= PADLright;                                                                          \
    }                                                                                              \
    if (g_CondorUnits[g_CondorCurUnit].pos.vy < g_CondorSnapFrom.y) {                              \
        dir |= PADLup;                                                                             \
    }                                                                                              \
    if (g_CondorUnits[g_CondorCurUnit].pos.vy > g_CondorSnapFrom.y) {                              \
        dir |= PADLdown;                                                                           \
    }                                                                                              \
    g_CondorSnapFrom.x = g_CondorCursor.x;                                                         \
    g_CondorSnapFrom.y = g_CondorCursor.y;                                                         \
    if (dir != 0) {                                                                                \
        CondorMoveCursor(dir);                                                                     \
    }                                                                                              \
    g_CondorCursor.x = g_CondorUnits[g_CondorCurUnit].pos.vx;                                      \
    g_CondorCursor.y = g_CondorUnits[g_CondorCurUnit].pos.vy

// Reads the pad and does what it says in the battle. The result is the end of the battle or 0.
s32 CondorPollInput(MATRIX* view, MATRIX* map) {
    CondorPoint point;
    CondorUnit* unit;
    u32 pad;
    s32 dir;
    s32 result;

    pad = InputReadPadsRaw();
    g_CondorPadHeld = pad;
    g_CondorPadPressed = (pad ^ g_CondorPadPrev) & pad;
    g_CondorPadPrev = pad;
    g_CondorPadRepeat = 0;
    result = 0;
    if (g_CondorResult != 0) {
        result = g_CondorResult;
    }
    if (g_CondorPadHeld & CONDOR_PAD_REPEATS) {
        if (g_CondorPadPressed & CONDOR_PAD_REPEATS) {
            g_CondorRepeatTimer = 10;
            g_CondorPadRepeat = g_CondorPadPressed;
        }
        g_CondorRepeatTimer--;
        if (g_CondorRepeatTimer < 0) {
            g_CondorRepeatTimer = 3;
            g_CondorPadRepeat = g_CondorPadHeld & CONDOR_PAD_REPEATS;
        }
    } else {
        g_CondorRepeatTimer = 10;
    }

    if (g_CondorSubMode != CONDOR_MODE_BATTLE) {
        CondorUpdateSubMode();
    } else if (g_CondorNotice != 0) {
        if (g_CondorPadPressed & (PADRright | PADRleft)) {
            if (g_CondorPadPressed & PADRright) {
                g_CondorLeaveAfterDuel = 0;
            } else {
                g_CondorLeaveAfterDuel = 1;
            }
            unit = &g_CondorUnits[g_CondorNextCurUnit];
            CondorStartLine(g_CondorCursor.x, g_CondorCursor.y, unit->pos.vx, unit->pos.vy);
            g_CondorSubMode = CONDOR_MODE_TO_UNIT;
            CondorSendCursor();
        }
        if (g_CondorPadPressed & (PADRdown | PADRup)) {
            CondorChangeLight(CONDOR_LIGHT_FULL);
            g_CondorPauseFlag = 0;
            g_CondorNotice = 0;
            CondorUploadName(g_CondorUnits[g_CondorCurUnit].type, g_CondorCurUnit);
        }
    } else {
        if (g_CondorPadPressed & PADRright) {
            switch (g_CondorUiState) {
            case CONDOR_UI_GOAL:
                if (g_CondorCanPlace != 0) {
                    g_CondorCanPlace = 0;
                    CondorPlayMenuSound(CONDOR_SOUND_OK);
                    g_CondorOrderStatus = CONDOR_ORDER_OPEN;
                    CondorConfirmGoal();
                    if (g_CondorOrderStatus != CONDOR_ORDER_CANCELLED) {
                        CondorClearSelection();
                        g_CondorPauseFlag = 1;
                        g_CondorMessageTimer = 30;
                        g_CondorPanels[CONDOR_PANEL_ORDER_SENT].x = -8;
                        g_CondorPanels[CONDOR_PANEL_ORDER_SENT].y = -25;
                        g_CondorSubMode = CONDOR_MODE_FROM_GOAL;
                        g_CondorUiState = CONDOR_UI_MAP;
                        CondorStartLine(g_CondorGoal.x, g_CondorGoal.y, g_CondorCursor.x, g_CondorCursor.y);
                        CondorSendCursor();
                    }
                } else {
                    CondorPlayMenuSound(CONDOR_SOUND_REFUSED);
                }
                break;
            case CONDOR_UI_COMMANDS:
                CondorPlayMenuSound(CONDOR_SOUND_OK);
                CondorStopSounds();
                CondorExecMenuSelection();
                break;
            case CONDOR_UI_MAP:
                if (g_CondorCurUnit != -1) {
                    CondorPlayMenuSound(CONDOR_SOUND_OK);
                    CondorFindUnitsAt(&g_CondorCursor);
                    if (g_CondorHitCount != 0) {
                        if (g_CondorHitCount == 1) {
                            if (g_CondorUnits[g_CondorCurUnit].type < CONDOR_ENEMY) {
                                CondorOpenCommands();
                            }
                        } else {
                            CondorChooseUnit();
                        }
                    }
                } else {
                    g_CondorDeployLineLight = 0xC0;
                    if (g_CondorCanPlace != 0) {
                        g_CondorSpawnPending++;
                    } else {
                        CondorPlayMenuSound(CONDOR_SOUND_REFUSED);
                    }
                }
                break;
            }
        }
        if (g_CondorPadPressed & PADRdown) {
            if (g_CondorBattleState == CONDOR_BATTLE_PLACING) {
                CondorPlayMenuSound(CONDOR_SOUND_OK);
                g_CondorSubMode = CONDOR_MODE_CONFIRM;
                g_CondorPauseFlag = 1;
                g_CondorCurUnit = -1;
                CondorDarkenMap();
                g_CondorFingerY = 16;
                g_CondorPanels[CONDOR_PANEL_FINGER].x = g_CondorCamX + 0x30;
                g_CondorPanels[CONDOR_PANEL_FINGER].y = g_CondorCamY + 0x5C;
                g_CondorUploadRect.x = 0x3C0;
                g_CondorUploadRect.y = 0xE0;
                g_CondorUploadRect.w = 0x40;
                g_CondorUploadRect.h = 0x10;
                LoadImage(&g_CondorUploadRect, (u_long*)&CONDOR_TEXTS[CONDOR_TEXT_CONFIRM * 16]);
#if defined(RETAIL_JP) || defined(CONDOR_WIDE_TEXT)
                DrawSync(0);
#endif
#ifndef CONDOR_WIDE_TEXT
                CondorUploadName(-1, 0);
#endif
            } else {
                switch (g_CondorUiState) {
                case CONDOR_UI_COMMANDS:
                    CondorPlayMenuSound(CONDOR_SOUND_BACK);
                    g_CondorUiState = CONDOR_UI_MAP;
                    CondorChangeLight(CONDOR_LIGHT_FULL);
                    break;
                case CONDOR_UI_GOAL:
                    CondorPlayMenuSound(CONDOR_SOUND_BACK);
                    g_CondorSubMode = CONDOR_MODE_TO_UNIT;
                    CondorStartLine(g_CondorGoal.x, g_CondorGoal.y, g_CondorCursor.x, g_CondorCursor.y);
                    CondorSendCursor();
                    break;
                }
            }
        }

        if (g_CondorUiState < CONDOR_UI_COMMANDS) {
            g_CondorCanPlace = 0;
            if (g_CondorPadHeld & (PADLup | PADLright | PADLdown | PADLleft)) {
                CondorMoveByPad();
                CondorTrySpawn();
                CondorClearSelection();
                g_CondorCursorMoved = 1;
            } else {
                g_CondorCursorHeld = 0;
                if (g_CondorCursorMoved == 1) {
                    g_CondorCursorMoved = 0;
                    g_CondorCurUnit = CondorFindUnitsAt(&g_CondorCursor);
                    CondorDrawUnitHpText();
                    g_CondorSnapFrom.x = g_CondorCursor.x;
                    g_CondorSnapFrom.y = g_CondorCursor.y;
                    if (g_CondorCurUnit != -1) {
                        if (g_CondorUnits[g_CondorCurUnit].flags == 0) {
                            g_CondorCurUnit = -1;
                        }
                        if (g_CondorCurUnit != -1) {
                            if (g_CondorCurUnit >= CONDOR_ALLIES) {
                                g_CondorPanelColor = 1;
                            } else {
                                g_CondorPanelColor = 0;
                            }
                            CONDOR_SNAP_CURSOR(dir);
                        }
                    }
                }
                CondorTrySpawn();
                if (g_CondorCurUnit != -1) {
                    g_CondorSnapFrom.x = g_CondorCursor.x;
                    g_CondorSnapFrom.y = g_CondorCursor.y;
                    CONDOR_SNAP_CURSOR(dir);
                }
            }
        } else if (g_CondorUiState == CONDOR_UI_COMMANDS) {
            if (g_CondorPadRepeat & PADLup) {
                CondorPlayMenuSound(CONDOR_SOUND_OK);
                if (g_CondorMenuCursor == 0) {
                    g_CondorMenuCursor = g_CondorCmdCount;
                    g_CondorFingerY = g_CondorMenuTop + g_CondorCmdCount * 16;
                }
                g_CondorMenuCursor--;
                g_CondorFingerY -= 16;
            }
            if (g_CondorPadRepeat & PADLdown) {
                CondorPlayMenuSound(CONDOR_SOUND_OK);
                if (g_CondorMenuCursor == g_CondorCmdCount - 1) {
                    g_CondorMenuCursor = -1;
                    g_CondorFingerY = g_CondorMenuTop - 16;
                }
                g_CondorMenuCursor++;
                g_CondorFingerY += 16;
            }
        } else {
            g_CondorCanPlace = 0;
            if (g_CondorPadHeld & (PADLup | PADLright | PADLdown | PADLleft)) {
                CondorMoveByPad();
                g_CondorOrderType = CONDOR_ORDER_GO;
            } else {
                g_CondorCursorHeld = 0;
                g_CondorSelectedTarget = CondorFindUnitsAt(&g_CondorGoal);
                if (g_CondorSelectedTarget != -1) {
                    g_CondorGoal.x = g_CondorUnits[g_CondorSelectedTarget].pos.vx;
                    g_CondorGoal.y = g_CondorUnits[g_CondorSelectedTarget].pos.vy;
                    if (g_CondorCurUnit == g_CondorSelectedTarget) {
                        g_CondorOrderType = CONDOR_ORDER_STAY;
                    } else if (g_CondorUnits[g_CondorSelectedTarget].type < CONDOR_ENEMY) {
                        if (g_CondorUnits[g_CondorCurUnit].type == CONDOR_REPAIRER) {
                            g_CondorOrderType = CONDOR_ORDER_HEAL;
                        } else {
                            g_CondorOrderType = CONDOR_ORDER_GO;
                        }
                    } else {
                        g_CondorOrderType = CONDOR_ORDER_ATTACK;
                    }
                } else {
                    g_CondorOrderType = CONDOR_ORDER_GO;
                }
            }
            if (g_CondorSubMode == CONDOR_MODE_BATTLE) {
                point.x = g_CondorGoal.x;
                point.y = CONDOR_MAP_HEIGHT - g_CondorGoal.y;
                point.z = -40;
                if (CondorCheckNoGround(0, &point) != 1) {
                    g_CondorCanPlace = 1;
                }
            }
        }

        if ((g_CondorPadPressed & PADstart) && g_CondorSubMode == CONDOR_MODE_BATTLE &&
            g_CondorBattleState != CONDOR_BATTLE_PLACING) {
            CondorPlayMenuSound(CONDOR_SOUND_OK);
            g_CondorSubMode = CONDOR_MODE_PAUSE;
            g_CondorPauseLight = g_CondorLight;
            g_CondorPauseStage = g_CondorStageId;
            CondorChangeLight(CONDOR_LIGHT_PAUSE);
            CondorUpdateUnitCounts();
            CondorStopSounds();
            g_CondorPauseX = g_CondorCursor.x - g_CondorCamX;
            g_CondorPauseY = g_CondorCursor.y - g_CondorCamY;
            g_CondorCursor.x = g_CondorCamX + 160;
            g_CondorCursor.y = g_CondorCamY + 104;
        }
        if ((g_CondorPadPressed & PADselect) && g_CondorUiState < CONDOR_UI_COMMANDS &&
            g_CondorSubMode == CONDOR_MODE_BATTLE && g_CondorBattleState != CONDOR_BATTLE_PLACING) {
            CondorShowPicture();
        }
        if (g_CondorPadPressed & PADL2) {
            CondorSlowDown();
        }
        if (g_CondorPadPressed & PADR2) {
            CondorSpeedUp();
        }
        if (g_CondorPadPressed & PADL1) {
            CondorSlowDown();
        }
        if (g_CondorPadPressed & PADR1) {
            CondorSpeedUp();
        }
    }
    SetRotMatrix(view);
    SetTransMatrix(view);
    return result;
}
