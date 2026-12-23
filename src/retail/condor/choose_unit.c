//! PSYQ=3.3
#include "condor.h"
#include "line.h"

#define CONDOR_CHOICES_IN_ROW 7

// Moves a unit of the choice along one axis.
static inline void CondorMoveChoice(s16* pos, s16 goal, u16* speed, u8* frac) {
    u16 step;

    if (*pos == goal) {
        *speed = 0;
    } else {
        step = *speed + *frac;
        *frac = step;
        step >>= 8;
        if (step != 0) {
            if (step >= 0x80) {
                step |= 0xFF00;
            }
            *pos += step;
        }
    }
}

static inline void CondorShowCurUnit(void) {
    CondorUploadName(g_CondorUnits[g_CondorCurUnit].type, g_CondorCurUnit);
    CondorDrawUnitHpText();
}

// Moves the units apart, lets the player choose one and moves them back. It has a result in its
// type but never sets one.
s16 CondorUpdateChoice(void) {
    CondorChoice* choice;
    CondorUnit* unit;
    s16 moving;
    s16 i;
    u16 j;

    switch (g_CondorPauseFlag) {
    case 1:
        choice = g_CondorChoices;
        moving = g_CondorChoiceCount;
        for (i = 0; i < g_CondorChoiceCount; choice++, i++) {
            if ((choice->stepX | choice->stepY) == 0) {
                moving--;
            } else {
                for (j = 0; j < 8; j++) {
                    CondorMoveChoice(&choice->pos.x, choice->goal.x, &choice->stepX, &choice->fracX);
                    CondorMoveChoice(&choice->pos.y, choice->goal.y, &choice->stepY, &choice->fracY);
                }
                unit = choice->unit;
                unit->view.vx = choice->pos.x;
                unit->view.vy = choice->pos.y;
            }
        }
        if (moving == 0) {
            g_CondorPauseFlag = 2;
        }
        break;
    case 2:
        if (g_CondorPadRepeat & PADLright) {
            CondorPlayMenuSound(1);
            g_CondorChoice++;
            if (g_CondorChoice >= g_CondorChoiceCount) {
                g_CondorChoice = 0;
            }
            g_CondorCurUnit = g_CondorChoices[g_CondorChoice].unit - g_CondorUnits;
            CondorShowCurUnit();
        }
        if (g_CondorPadRepeat & PADLleft) {
            CondorPlayMenuSound(1);
            g_CondorChoice--;
            if (g_CondorChoice < 0) {
                g_CondorChoice = g_CondorChoiceCount - 1;
            }
            g_CondorCurUnit = g_CondorChoices[g_CondorChoice].unit - g_CondorUnits;
            CondorShowCurUnit();
        }
        if (g_CondorPadPressed & (PADRright | PADRdown)) {
            if (g_CondorPadPressed & PADRright) {
                g_CondorOrderStatus = 1;
                CondorPlayMenuSound(1);
            } else {
                g_CondorOrderStatus = 2;
                CondorPlayMenuSound(4);
            }
            choice = g_CondorChoices;
            for (i = 0; i < g_CondorChoiceCount; i++, choice++) {
                unit = choice->unit;
                CondorInitLineStep(unit->view.vx, unit->view.vy, choice->home.x, choice->home.y);
                choice->stepX = g_CondorLineStepX;
                choice->stepY = g_CondorLineStepY;
                choice->fracX = choice->fracY = 0;
                choice->goal.x = choice->home.x;
                choice->goal.y = choice->home.y;
                choice->goal.z = choice->home.z;
                unit->view.vz = choice->home.z;
            }
            g_CondorPauseFlag = 3;
        } else {
            for (i = 0; i < g_CondorChoiceCount; i++) {
            }
        }
        break;
    case 3:
        choice = g_CondorChoices;
        moving = g_CondorChoiceCount;
        for (i = 0; i < g_CondorChoiceCount; choice++, i++) {
            if ((choice->stepX | choice->stepY) == 0) {
                moving--;
            } else {
                for (j = 0; j < 8; j++) {
                    CondorMoveChoice(&choice->pos.x, choice->goal.x, &choice->stepX, &choice->fracX);
                    CondorMoveChoice(&choice->pos.y, choice->goal.y, &choice->stepY, &choice->fracY);
                }
                unit = choice->unit;
                unit->view.vx = choice->pos.x;
                unit->view.vy = choice->pos.y;
            }
        }
        if (moving == 0) {
            choice = g_CondorChoices;
            for (i = 0; i < g_CondorChoiceCount; i++, choice++) {
                unit = choice->unit;
                unit->view.vx = choice->home.x;
                unit->view.vy = choice->home.y;
                unit->view.vz = choice->home.z;
                unit->angle.vy = choice->spin;
                unit->dir = choice->dir;
            }
            if (g_CondorOrderStatus == 1) {
                g_CondorCurUnit = g_CondorChoices[g_CondorChoice].index;
            } else {
                g_CondorCurUnit = g_CondorChoiceOldUnit;
            }
            CondorShowCurUnit();
            g_CondorSubMode = CONDOR_MODE_BATTLE;
            g_CondorPauseFlag = 0;
            if (g_CondorUiState == CONDOR_UI_MAP) {
                if (g_CondorOrderStatus == 1 && g_CondorUnits[g_CondorCurUnit].type < 16) {
                    CondorOpenCommands();
                } else {
                    g_CondorNextPhase = CONDOR_LIGHT_FULL;
                    g_CondorBufDirty0 = g_CondorBufDirty1 = 1;
                }
            }
            if (g_CondorUiState == CONDOR_UI_GOAL) {
                if (g_CondorOrderStatus == 1) {
                    g_CondorSelectedTarget = g_CondorCurUnit;
                }
                g_CondorCurUnit = g_CondorChoiceOldUnit;
            }
            g_CondorChoiceDone++;
        }
        break;
    }
}
