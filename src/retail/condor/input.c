//! PSYQ=3.3
#include "condor.h"
#include "line.h"

#define CONDOR_SAVED_PICTURE 0x80150000
#define CONDOR_HELP_PICTURE 0x80168000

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
    g_CondorOrderStatus = 0;
    g_CondorChoice = 0;
    g_CondorChoiceCount = g_CondorHitCount;
    if (g_CondorHitCount > 7) {
        half = 0x60;
        g_CondorBoxW = 0x100;
        g_CondorBoxH = (s16)(g_CondorHitCount / 7) * 32 + 0x30;
    } else {
        half = g_CondorHitCount / 2 * 32;
        g_CondorBoxW = g_CondorHitCount * 32 + 0x20;
        if ((g_CondorHitCount & 1) == 0) {
            half -= 0x10;
            g_CondorBoxW = g_CondorHitCount * 32 + 0x10;
        }
        g_CondorBoxH = 0x30;
    }

    if (g_CondorUiState != 3) {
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
    goalX = x - (s16)(half + 0x100);
    goalY = y - 0x1F0;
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
        CondorStartLine(unit->pos.vx, unit->pos.vy, goalX + 0x100, goalY + 0x200);
        choice->stepX = g_CondorLineStepX;
        choice->stepY = g_CondorLineStepY;
        choice->fracX = choice->fracY = 0;
        choice->goal.x = goalX;
        choice->goal.y = goalY;
        goalX += 32;
        unit->view.vz = g_CondorCurZ - 80;
        unit->angle.vy = 0;
        if (i == 6 || i == 13) {
            goalX = left;
            goalY += 32;
        }
    }

    g_CondorSubMode = 15;
    g_CondorPauseFlag = 1;
    if (g_CondorBuffers[g_CondorBufIdx].tiles[0].r0 > 80) {
        g_CondorPhase = 1;
    } else {
        g_CondorPhase = 3;
    }
    g_CondorNextPhase = 2;
    g_CondorBufDirty0 = g_CondorBufDirty1 = 1;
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
        CondorUpdateInput();
    }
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

// Looks if a soldier can be placed at the cursor. The result is 0 if it can.
s32 CondorTrySpawn(void) {
    CondorPoint point;

    if (g_CondorSubMode != 0) {
        return 1;
    }
    if (g_CondorEndFlag != 0 || g_CondorCurUnit != -1) {
        return 1;
    }
    if (g_CondorAllyCount < CONDOR_ALLIES) {
        if (g_CondorBattleState == 1) {
            if (g_CondorCursor.y >= 0x2A0) {
                return 1;
            }
        } else if (g_CondorCursor.y >= g_CondorDeployLineY) {
            return 1;
        }
        point.z = -40;
        point.x = g_CondorCursor.x;
        point.y = 0x400 - g_CondorCursor.y;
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

// The tiles take their colors from another line, so that this one can change.
static inline void CondorHideMapTiles(void) {
    CondorBuffer* buf;
    SPRT_16* tile;
    u16 clut;
    s32 y;
    s32 x;

    buf = g_CondorDrawBuf;
    clut = GetClut(0, 0x1F8);
    tile = buf->tiles;
    for (y = 0; y < 14; y++) {
        for (x = 0; x < 21; x++) {
            tile->clut = clut;
            tile->b0 = 0x80;
            tile->g0 = 0x80;
            tile->r0 = 0x80;
            tile++;
        }
    }
}

// The colors of the picture, a little lighter.
static inline void CondorShowPictureTiles(void) {
    CondorBuffer* buf;
    SPRT_16* tile;
    u16 clut;
    s32 y;
    s32 x;

    buf = g_CondorDrawBuf;
    clut = GetClut(0, 0x1F0);
    tile = buf->tiles;
    for (y = 0; y < 14; y++) {
        for (x = 0; x < 21; x++) {
            tile->clut = clut;
            tile->b0 = 0xA0;
            tile->g0 = 0xA0;
            tile->r0 = 0xA0;
            tile++;
        }
    }
}

static inline void CondorSetChannel(s32 cmd, s32 param) {
    g_AkaoCmd.opcode = cmd;
    g_CondorSoundParam1 = 0x40;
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
    g_AkaoCmd.opcode = 0x2B;
    g_CondorSoundParam1 = 0x40;
    g_CondorSoundParam2 = 1;
    AkaoExec();
    CondorSetChannel(0x28, 0);
    CondorSetChannel(0x29, 0);
    CondorSetChannel(0x2A, 0);

    g_CondorUploadRect.x = 0x140;
    g_CondorUploadRect.y = 0;
    g_CondorUploadRect.w = 0xA0;
    g_CondorUploadRect.h = 0xDC;
    g_CondorSavedCamX = g_CondorCamX;
    g_CondorSavedCamY = g_CondorCamY;
    StoreImage(&g_CondorUploadRect, (u_long*)(CONDOR_SAVED_PICTURE + 0x220));
    DrawSync(0);
    g_CondorUploadRect.x = 0;
    g_CondorUploadRect.y = 0x1F0;
    g_CondorUploadRect.w = 0x100;
    g_CondorUploadRect.h = 1;
    StoreImage(&g_CondorUploadRect, (u_long*)(CONDOR_SAVED_PICTURE + 0x14));
    DrawSync(0);
    g_CondorUploadRect.x = 0;
    g_CondorUploadRect.y = 0x1F0;
    g_CondorUploadRect.w = 0x100;
    g_CondorUploadRect.h = 1;
    LoadImage(&g_CondorUploadRect, (u_long*)black);
    DrawSync(0);

    CondorHideMapTiles();
    CondorSwapFrame();
    CondorDrawScene();
    CondorHideMapTiles();
    CondorSwapFrame();
    CondorDrawScene();
    CondorHideMapTiles();
    CondorSwapFrame();
    CondorDrawScene();
    g_CondorSubMode = 14;
    DrawSync(0);
    VSync(0);
    SetDispMask(0);

    g_CondorCamX = 0;
    g_CondorCamY = 6;
    g_CondorUploadRect.x = 0x140;
    g_CondorUploadRect.y = 0;
    g_CondorUploadRect.w = 0xA0;
    g_CondorUploadRect.h = 0xDC;
    LoadImage(&g_CondorUploadRect, (u_long*)(CONDOR_HELP_PICTURE + 0x220));
    DrawSync(0);
    g_CondorUploadRect.x = 0;
    g_CondorUploadRect.y = 0x1F0;
    g_CondorUploadRect.w = 0x100;
    g_CondorUploadRect.h = 1;
    LoadImage(&g_CondorUploadRect, (u_long*)(CONDOR_HELP_PICTURE + 0x14));
    DrawSync(0);
    CondorShowPictureTiles();
    CondorSwapFrame();
    CondorDrawScene();
    CondorShowPictureTiles();
    CondorSwapFrame();
    CondorDrawScene();
    CondorShowPictureTiles();
    CondorSwapFrame();
    CondorDrawScene();
    VSync(0);
    SetDispMask(1);
}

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

// Moves the cursor to the current unit and the camera with it. An inline function gives other code here.
#define CONDOR_SNAP_CURSOR(dir)                                                                    \
    dir = 0;                                                                                       \
    if (g_CondorUnits[g_CondorCurUnit].pos.vx < g_CondorSnapFrom.x) {                              \
        dir |= 0x8000;                                                                             \
    }                                                                                              \
    if (g_CondorUnits[g_CondorCurUnit].pos.vx > g_CondorSnapFrom.x) {                              \
        dir |= 0x2000;                                                                             \
    }                                                                                              \
    if (g_CondorUnits[g_CondorCurUnit].pos.vy < g_CondorSnapFrom.y) {                              \
        dir |= 0x1000;                                                                             \
    }                                                                                              \
    if (g_CondorUnits[g_CondorCurUnit].pos.vy > g_CondorSnapFrom.y) {                              \
        dir |= 0x4000;                                                                             \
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
#if defined(RETAIL_JP) || defined(CONDOR_WIDE_TEXT)
                DrawSync(0);
#endif
#ifndef CONDOR_WIDE_TEXT
                CondorUploadName(-1, 0);
#endif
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
