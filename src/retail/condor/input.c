//! PSYQ=3.3
#include "condor.h"
#include "line.h"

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
        unit->view.vz = g_CondorScreenDist - 80;
        unit->angle.vy = 0;
        if (i == 6 || i == 13) {
            goalX = left;
            goalY += 32;
        }
    }

    g_CondorSubMode = CONDOR_MODE_CHOICE;
    g_CondorPauseFlag = 1;
    if (g_CondorBuffers[g_CondorBufIdx].tiles[0].r0 > 80) {
        g_CondorPhase = CONDOR_LIGHT_FULL;
    } else {
        g_CondorPhase = CONDOR_LIGHT_PAUSE;
    }
    g_CondorNextPhase = CONDOR_LIGHT_MENU;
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
