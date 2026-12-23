//! PSYQ=3.3

#include <common.h>

typedef struct {
    /* 0x00 */ u16 flags;
    /* 0x02 */ u8 pad02[0x03];
    /* 0x05 */ u8 deadFlag;
    /* 0x06 */ u8 pad06[0x27];
    /* 0x2D */ u8 duelFlag;
    /* 0x2E */ u8 pad2E[0x4A];
} CondorUnit;

extern s32 g_CondorSubMode;
extern s16 g_CondorFlagD;
extern CondorUnit g_CondorUnits[];
extern s16 g_CondorDuelAbort;
extern s16 g_CondorFocusUnitIdx;
extern s16 g_CondorSelectedUnit;
extern s16 g_CondorFlagC;
extern s32 g_CondorGameMode;
extern s16 g_CondorFlag3;
extern s16 g_CondorFlag4;
extern s16 g_CondorFlag5;

s16 CondorCanControlUnit(CondorUnit* unit);
void CondorRefreshHighlight(void);

void CondorEndMeleeDuel(s32 unitA, s32 unitB) {
    g_CondorSubMode = 0;
    g_CondorFlagD = 0;
    g_CondorUnits[unitA].duelFlag = 0;
    g_CondorUnits[unitB].duelFlag = 0;

    if (g_CondorDuelAbort == 0) {
        g_CondorSelectedUnit = g_CondorFocusUnitIdx;
        if (g_CondorUnits[g_CondorFocusUnitIdx].flags != 0 &&
            g_CondorUnits[g_CondorFocusUnitIdx].deadFlag == 0) {
            g_CondorFlagC = 0;
            if (CondorCanControlUnit(&g_CondorUnits[g_CondorFocusUnitIdx]) != 0) {
                CondorRefreshHighlight();
            } else {
                g_CondorFlag3 = 1;
                g_CondorFlag5 = 1;
                g_CondorFlag4 = 1;
            }
        } else {
            g_CondorFlag3 = 1;
            g_CondorFlag5 = 1;
            g_CondorFlag4 = 1;
        }
    } else {
        g_CondorGameMode = 1;
        g_CondorSelectedUnit = -1;
        g_CondorFlag3 = 1;
        g_CondorFlag5 = 1;
        g_CondorFlag4 = 1;
    }

    g_CondorDuelAbort = 0;
}
