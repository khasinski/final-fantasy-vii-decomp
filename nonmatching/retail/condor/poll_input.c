//! PSYQ=3.3
#include "condor.h"
#include "line.h"

static inline void CondorStopSounds(void) {
    g_AkaoCmd.opcode = 0x28;
    g_CondorSoundParam1 = 0x40;
    g_CondorSoundParam2 = 0;
    AkaoExec();
    g_AkaoCmd.opcode = 0x29;
    g_CondorSoundParam1 = 0x40;
    g_CondorSoundParam2 = 0;
    AkaoExec();
    g_AkaoCmd.opcode = 0x2A;
    g_CondorSoundParam1 = 0x40;
    g_CondorSoundParam2 = 0;
    AkaoExec();
}

// The cursor goes along the line by itself, faster and faster.
static inline void CondorSendCursor(void) {
    g_CondorCursorSpeed = 1;
    g_CondorCursorMaxSpeed = 16;
    g_CondorLineStepAbsX = g_CondorLineStepX;
    g_CondorLineStepAbsY = g_CondorLineStepY;
}

// Opens the menu of commands for the current unit.
inline s32 CondorRefreshUnitUi(void) {
    if (g_CondorBattleState == 1) {
        return;
    }
    if (g_CondorCurUnit == -1) {
        return 0;
    }
    CondorDrawUnitHpText();
    g_CondorUiState = 2;
    g_CondorMenuCursor = 0;
    g_CondorMenuOffsetX = -8;
    g_CondorConfirmX = -8;
    g_CondorMenuOpen = 1;
    g_CondorConfirmY = 1;
    CondorDarkenMap();
    CondorSetupUnitUi();
    return 0;
}

inline void CondorClearSelection(void) {
    g_CondorCurUnit = -1;
    g_CondorSelectionScale = 0x100;
    g_CondorSelectionAngle = 0;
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
    if (g_CondorPadHeld & 0x80) {
        CondorMoveHeldCursor();
    }
}

static inline void CondorSlowDown(void) {
    CondorPlayMenuSound(1);
    if (g_CondorSpeedStep >= 2) {
        g_CondorSpeedStep--;
    }
}

static inline void CondorSpeedUp(void) {
    CondorPlayMenuSound(1);
    if (g_CondorSpeedStep < 4) {
        g_CondorSpeedStep++;
    }
}

// Left: the address of the cursor is loaded too early in CondorSnapPoint; registers in CondorSnapPointAgain.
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
    if (g_CondorPadHeld & 0xF00F) {
        if (g_CondorPadPressed & 0xF00F) {
            g_CondorRepeatTimer = 10;
            g_CondorPadRepeat = g_CondorPadPressed;
        }
        g_CondorRepeatTimer--;
        if (g_CondorRepeatTimer < 0) {
            g_CondorRepeatTimer = 3;
            g_CondorPadRepeat = g_CondorPadHeld & 0xF00F;
        }
    } else {
        g_CondorRepeatTimer = 10;
    }

    if (g_CondorSubMode != 0) {
        CondorUpdateSubMode();
    } else if (g_CondorEndFlag != 0) {
        if (g_CondorPadPressed & 0xA0) {
            if (g_CondorPadPressed & 0x20) {
                g_CondorDuelAbort = 0;
            } else {
                g_CondorDuelAbort = 1;
            }
            unit = &g_CondorUnits[g_CondorNextCurUnit];
            CondorStartLine(g_CondorCursor.x, g_CondorCursor.y, unit->pos.vx, unit->pos.vy);
            g_CondorSubMode = 2;
            CondorSendCursor();
        }
        if (g_CondorPadPressed & 0x50) {
            CondorStartPhase(1);
            g_CondorPauseFlag = 0;
            g_CondorEndFlag = 0;
            CondorUploadName(g_CondorUnits[g_CondorCurUnit].type, g_CondorCurUnit);
        }
    } else {
        if (g_CondorPadPressed & 0x20) {
            switch (g_CondorUiState) {
            case 3:
                if (g_CondorCanPlace != 0) {
                    g_CondorCanPlace = 0;
                    CondorPlayMenuSound(1);
                    g_CondorOrderStatus = 0;
                    CondorDispatchUnitCmd();
                    if (g_CondorOrderStatus != 2) {
                        CondorClearSelection();
                        g_CondorPauseFlag = 1;
                        g_CondorMessageTimer = 30;
                        g_CondorPanels[10].x = -8;
                        g_CondorPanels[10].y = -25;
                        g_CondorSubMode = 3;
                        g_CondorUiState = 1;
                        CondorStartLine(g_CondorGoal.x, g_CondorGoal.y, g_CondorCursor.x, g_CondorCursor.y);
                        CondorSendCursor();
                    }
                } else {
                    CondorPlayMenuSound(3);
                }
                break;
            case 2:
                CondorPlayMenuSound(1);
                CondorStopSounds();
                CondorExecMenuSelection();
                break;
            case 1:
                if (g_CondorCurUnit != -1) {
                    CondorPlayMenuSound(1);
                    CondorFindOrderTargets(&g_CondorCursor);
                    if (g_CondorHitCount != 0) {
                        if (g_CondorHitCount == 1) {
                            if (g_CondorUnits[g_CondorCurUnit].type < 16) {
                                CondorRefreshUnitUi();
                            }
                        } else {
                            CondorChooseUnit();
                        }
                    }
                } else {
                    g_CondorFlashTimer = 0xC0;
                    if (g_CondorCanPlace != 0) {
                        g_CondorSpawnPending++;
                    } else {
                        CondorPlayMenuSound(3);
                    }
                }
                break;
            }
        }
        if (g_CondorPadPressed & 0x40) {
            if (g_CondorBattleState == 1) {
                CondorPlayMenuSound(1);
                g_CondorSubMode = 10;
                g_CondorPauseFlag = 1;
                g_CondorCurUnit = -1;
                CondorDarkenMap();
                g_CondorConfirmY = 16;
                g_CondorPanels[6].x = g_CondorCamX + 0x30;
                g_CondorPanels[6].y = g_CondorCamY + 0x5C;
                g_CondorUploadRect.x = 0x3C0;
                g_CondorUploadRect.y = 0xE0;
                g_CondorUploadRect.w = 0x40;
                g_CondorUploadRect.h = 0x10;
                LoadImage(&g_CondorUploadRect, (u_long*)&CONDOR_TEXTS[208]);
                CondorUploadName(-1, 0);
            } else {
                switch (g_CondorUiState) {
                case 2:
                    CondorPlayMenuSound(4);
                    g_CondorUiState = 1;
                    CondorStartPhase(1);
                    break;
                case 3:
                    CondorPlayMenuSound(4);
                    g_CondorSubMode = 2;
                    CondorStartLine(g_CondorGoal.x, g_CondorGoal.y, g_CondorCursor.x, g_CondorCursor.y);
                    CondorSendCursor();
                    break;
                }
            }
        }

        if (g_CondorUiState < 2) {
            g_CondorCanPlace = 0;
            if (g_CondorPadHeld & 0xF000) {
                CondorMoveByPad();
                CondorTrySpawn();
                CondorClearSelection();
                g_CondorFlagC = 1;
            } else {
                g_CondorCursorHeld = 0;
                if (g_CondorFlagC == 1) {
                    g_CondorFlagC = 0;
                    g_CondorCurUnit = CondorFindOrderTargets(&g_CondorCursor);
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
                            dir = 0;
                            if (g_CondorUnits[g_CondorCurUnit].pos.vx < g_CondorSnapFrom.x) {
                                dir |= 0x8000;
                            }
                            if (g_CondorUnits[g_CondorCurUnit].pos.vx > g_CondorSnapFrom.x) {
                                dir |= 0x2000;
                            }
                            if (g_CondorUnits[g_CondorCurUnit].pos.vy < g_CondorSnapFrom.y) {
                                dir |= 0x1000;
                            }
                            if (g_CondorUnits[g_CondorCurUnit].pos.vy > g_CondorSnapFrom.y) {
                                dir |= 0x4000;
                            }
                            g_CondorSnapFrom.x = g_CondorCursor.x;
                            g_CondorSnapFrom.y = g_CondorCursor.y;
                            if (dir != 0) {
                                CondorMoveCursor(dir);
                            }
                            g_CondorCursor.x = g_CondorUnits[g_CondorCurUnit].pos.vx;
                            g_CondorCursor.y = g_CondorUnits[g_CondorCurUnit].pos.vy;
                        }
                    }
                }
                CondorTrySpawn();
                if (g_CondorCurUnit != -1) {
                    g_CondorSnapFrom.x = g_CondorCursor.x;
                    g_CondorSnapFrom.y = g_CondorCursor.y;
                    dir = 0;
                    if (g_CondorUnits[g_CondorCurUnit].pos.vx < g_CondorSnapFrom.x) {
                        dir |= 0x8000;
                    }
                    if (g_CondorUnits[g_CondorCurUnit].pos.vx > g_CondorSnapFrom.x) {
                        dir |= 0x2000;
                    }
                    if (g_CondorUnits[g_CondorCurUnit].pos.vy < g_CondorSnapFrom.y) {
                        dir |= 0x1000;
                    }
                    if (g_CondorUnits[g_CondorCurUnit].pos.vy > g_CondorSnapFrom.y) {
                        dir |= 0x4000;
                    }
                    g_CondorSnapFrom.x = g_CondorCursor.x;
                    g_CondorSnapFrom.y = g_CondorCursor.y;
                    if (dir != 0) {
                        CondorMoveCursor(dir);
                    }
                    g_CondorCursor.x = g_CondorUnits[g_CondorCurUnit].pos.vx;
                    g_CondorCursor.y = g_CondorUnits[g_CondorCurUnit].pos.vy;
                }
            }
        } else if (g_CondorUiState == 2) {
            if (g_CondorPadRepeat & 0x1000) {
                CondorPlayMenuSound(1);
                if (g_CondorMenuCursor == 0) {
                    g_CondorMenuCursor = g_CondorCmdCount;
                    g_CondorConfirmY = g_CondorMenuOpen + g_CondorCmdCount * 16;
                }
                g_CondorMenuCursor--;
                g_CondorConfirmY -= 16;
            }
            if (g_CondorPadRepeat & 0x4000) {
                CondorPlayMenuSound(1);
                if (g_CondorMenuCursor == g_CondorCmdCount - 1) {
                    g_CondorMenuCursor = -1;
                    g_CondorConfirmY = g_CondorMenuOpen - 16;
                }
                g_CondorMenuCursor++;
                g_CondorConfirmY += 16;
            }
        } else {
            g_CondorCanPlace = 0;
            if (g_CondorPadHeld & 0xF000) {
                CondorMoveByPad();
                g_CondorOrderType = 3;
            } else {
                g_CondorCursorHeld = 0;
                g_CondorSelectedTarget = CondorFindOrderTargets(&g_CondorGoal);
                if (g_CondorSelectedTarget != -1) {
                    g_CondorGoal.x = g_CondorUnits[g_CondorSelectedTarget].pos.vx;
                    g_CondorGoal.y = g_CondorUnits[g_CondorSelectedTarget].pos.vy;
                    if (g_CondorCurUnit == g_CondorSelectedTarget) {
                        g_CondorOrderType = 4;
                    } else if (g_CondorUnits[g_CondorSelectedTarget].type < 16) {
                        if (g_CondorUnits[g_CondorCurUnit].type == 12) {
                            g_CondorOrderType = 2;
                        } else {
                            g_CondorOrderType = 3;
                        }
                    } else {
                        g_CondorOrderType = 0;
                    }
                } else {
                    g_CondorOrderType = 3;
                }
            }
            if (g_CondorSubMode == 0) {
                point.x = g_CondorGoal.x;
                point.y = 0x400 - g_CondorGoal.y;
                point.z = -40;
                if (CondorCheckNoGround(0, &point) != 1) {
                    g_CondorCanPlace = 1;
                }
            }
        }

        if ((g_CondorPadPressed & 0x800) && g_CondorSubMode == 0 && g_CondorBattleState != 1) {
            CondorPlayMenuSound(1);
            g_CondorSubMode = 9;
            g_CondorPausePhase = g_CondorPhase;
            g_CondorPauseStage = g_CondorStageId;
            CondorStartPhase(3);
            CondorUpdateUnitCounts();
            CondorStopSounds();
            g_CondorPauseX = g_CondorCursor.x - g_CondorCamX;
            g_CondorPauseY = g_CondorCursor.y - g_CondorCamY;
            g_CondorCursor.x = g_CondorCamX + 160;
            g_CondorCursor.y = g_CondorCamY + 104;
        }
        if ((g_CondorPadPressed & 0x100) && g_CondorUiState < 2 && g_CondorSubMode == 0 && g_CondorBattleState != 1) {
            CondorShowPicture();
        }
        if (g_CondorPadPressed & 1) {
            CondorSlowDown();
        }
        if (g_CondorPadPressed & 2) {
            CondorSpeedUp();
        }
        if (g_CondorPadPressed & 4) {
            CondorSlowDown();
        }
        if (g_CondorPadPressed & 8) {
            CondorSpeedUp();
        }
    }
    SetRotMatrix(view);
    SetTransMatrix(view);
    return result;
}
