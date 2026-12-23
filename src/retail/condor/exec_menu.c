//! PSYQ=3.3

#include <common.h>

typedef struct {
    /* 0x00 */ u16 flags;
    /* 0x02 */ u8 state;
    /* 0x03 */ u8 pad03[0x11];
    /* 0x14 */ u8 unk14;
    /* 0x15 */ u8 pad15[0x0F];
    /* 0x24 */ u16 unk24;
    /* 0x26 */ u16 targetX;
    /* 0x28 */ u16 targetY;
    /* 0x2A */ u8 pad2A[0x0A];
    /* 0x34 */ u16 dir;
    /* 0x36 */ u16 unk36;
    /* 0x38 */ u8 pad38[0x20];
    /* 0x58 */ s16 vel[3];
    /* 0x5E */ u8 pad5E[0x1A];
} CondorUnit;

typedef struct {
    /* 0x0 */ u16 cmd;
    /* 0x2 */ u16 pad02;
    /* 0x4 */ s32 param1;
    /* 0x8 */ s32 param2;
} CondorAkaoCmd;

extern u8 g_CondorCmdCount;
extern u8 g_CondorCmd0;
extern u8 g_CondorCmd1;
extern u8 g_CondorCmd2;
extern u8 g_CondorActiveCmd;
extern s16 g_CondorMenuCursor;
extern s16 g_CondorCurUnit;
extern s16 g_CondorUnkC428;
extern s32 g_CondorUiState;
extern s32 g_CondorSubMode;
extern s16 g_CondorFadeMode;
extern s16 g_CondorFadePending0;
extern s16 g_CondorFadePending1;
extern u16 g_CondorCursor[2];
extern u16 g_CondorTargetPos[2];
extern u16 g_CondorCamAngle0;
extern u16 g_CondorCamAngle1;
extern u16 g_CondorCamStep;
extern s16 g_CondorUnkC5DC;
extern CondorUnit g_CondorUnits[];
extern CondorAkaoCmd g_AkaoCmd;

void AkaoExec(void);
void CondorOpenSubMenu(void);

void CondorExecMenuSelection(void) {
    u8 cmd;
    CondorUnit* unit;

    if (g_CondorCmdCount == 0) {
        g_CondorCmd0 = 7;
    }

    cmd = g_CondorCmd0;
    if (g_CondorMenuCursor == 1) {
        cmd = g_CondorCmd1;
    }
    if (g_CondorMenuCursor == 2) {
        cmd = g_CondorCmd2;
    }

    unit = &g_CondorUnits[g_CondorCurUnit];
    switch (cmd) {
    case 0:
        if (!(unit->unk24 & 0x80)) {
            unit->state = 10;
            g_CondorUiState = 1;
            unit->dir = 0;
            unit->targetY = 0;
            unit->targetX = 0;
            unit->vel[1] = 0;
            unit->vel[0] = 0;
            g_CondorFadeMode = 1;
            g_CondorFadePending1 = 1;
            g_CondorFadePending0 = 1;
            g_CondorCurUnit = -1;
            g_CondorUnkC428 = 1;
        } else {
            g_AkaoCmd.cmd = 0x2B;
            g_AkaoCmd.param1 = 0x40;
            g_AkaoCmd.param2 = 3;
            AkaoExec();
        }
        break;

    case 1:
        g_CondorUiState = 1;
        g_CondorFadeMode = 1;
        g_CondorFadePending1 = 1;
        g_CondorFadePending0 = 1;
        g_CondorCurUnit = -1;
        g_CondorUnkC428 = 1;
        break;

    case 2:
        CondorOpenSubMenu();
        g_CondorUiState = 1;
        g_CondorFadeMode = 1;
        g_CondorFadePending1 = 1;
        g_CondorFadePending0 = 1;
        g_CondorCurUnit = -1;
        g_CondorUnkC428 = 1;
        break;

    case 3:
        g_CondorUiState = 3;
        g_CondorActiveCmd = 3;
        g_CondorTargetPos[0] = g_CondorCursor[0];
        g_CondorTargetPos[1] = g_CondorCursor[1];
        break;

    case 4:
        g_CondorUiState = 1;
        g_CondorFadeMode = 1;
        g_CondorFadePending1 = 1;
        g_CondorFadePending0 = 1;
        g_CondorCurUnit = -1;
        g_CondorUnkC428 = 1;
        break;

    case 5:
        g_CondorCamStep = 0;
        g_CondorCamAngle0 = g_CondorUnits[g_CondorCurUnit].unk36;
        g_CondorCamAngle1 = (g_CondorCamAngle0 + 512) & 0xFFF;
        g_CondorUnkC5DC = unit->unk14;
        g_CondorSubMode = 16;
        break;

    default:
        g_CondorUiState = 1;
        g_CondorFadeMode = 1;
        g_CondorFadePending1 = 1;
        g_CondorFadePending0 = 1;
        g_CondorCurUnit = -1;
        g_CondorUnkC428 = 1;
        break;
    }
}
