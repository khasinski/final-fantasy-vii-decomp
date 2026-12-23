#ifndef CONDOR_OPEN_MENU_H
#define CONDOR_OPEN_MENU_H

#include "condor.h"

// Stops the battle and shows a menu about a unit.
static inline void CondorOpenUnitMenu(s32 kind, s16 title, s16 index) {
    g_CondorEndFlag = kind;
    g_CondorIntroStep = 0;
    g_CondorNextCurUnit = index;
    g_CondorUploadIconId = title;
    CondorUploadName(g_CondorUnits[index].type, index);
#ifndef RETAIL_JP // the first version keeps the cursor where it was
    g_CondorMenuCursor = 0;
    g_CondorMenuOffsetX = -8;
    g_CondorConfirmX = -8;
    g_CondorMenuOpen = 1;
    g_CondorConfirmY = 1;
#endif
    CondorPlaySound(2, 1);
    CondorPlaySound(0, 2);
    CondorPlaySound(0, 3);
    CondorPlaySound(0, 4);
    g_CondorPauseFlag = 1;
    g_CondorIntroStep = 0;
    g_CondorBannerY = -32;
    CondorInitStagePhase();
    g_CondorSubMode = 17;
}

#endif
