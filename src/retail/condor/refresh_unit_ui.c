//! PSYQ=3.3

#include <common.h>

typedef struct {
    /* 0x0000 */ u8 unk00;
    /* 0x0001 */ u8 pad01[0x69BB];
} CondorStageData;

extern s32 g_CondorMode;
extern s16 g_CondorSelectedUnit;
extern s32 g_CondorUiState;
extern s32 g_CondorCurStage;
extern CondorStageData g_CondorStages[];
extern s16 g_CondorUnkB1C;
extern s16 g_CondorUnkB08;
extern s16 g_CondorUnkB10;
extern s16 g_CondorUnkB04;
extern s16 g_CondorUnkB0C;
extern s16 g_CondorUnkB78;
extern s16 g_CondorUnkB84;
extern s16 g_CondorUnkB7C;
extern s16 g_CondorUnkB80;

void CondorDrawUnitHpText(void);
void CondorSetupUnitUi(void);

s32 CondorRefreshUnitUi(void) {
    if (g_CondorMode == 1) {
        return;
    }
    if (g_CondorSelectedUnit == -1) {
        return 0;
    }

    CondorDrawUnitHpText();
    g_CondorUiState = 2;
    g_CondorUnkB1C = 0;
    g_CondorUnkB08 = -8;
    g_CondorUnkB10 = -8;
    g_CondorUnkB04 = 1;
    g_CondorUnkB0C = 1;

    if (g_CondorStages[g_CondorCurStage].unk00 > 0x50) {
        g_CondorUnkB78 = 1;
    } else {
        g_CondorUnkB78 = 3;
    }

    g_CondorUnkB84 = 2;
    g_CondorUnkB7C = 1;
    g_CondorUnkB80 = 1;
    CondorSetupUnitUi();
    return 0;
}
