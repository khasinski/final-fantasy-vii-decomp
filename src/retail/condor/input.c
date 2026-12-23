//! PSYQ=3.3
#include "condor.h"
#include "line.h"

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
