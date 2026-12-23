//! PSYQ=3.3

#include <common.h>

typedef struct {
    /* 0x00 */ u16 flags;
    /* 0x02 */ u8 pad02[0x04];
    /* 0x06 */ u16 id;
    /* 0x08 */ u8 pad08[0x0C];
    /* 0x14 */ u8 unk14;
    /* 0x15 */ u8 pad15[0x1F];
    /* 0x34 */ u16 dir;
    /* 0x36 */ u16 unk36;
    /* 0x38 */ u8 pad38[0x40];
} CondorUnit;

typedef struct {
    /* 0x0 */ u16 cmd;
    /* 0x2 */ u16 pad02;
    /* 0x4 */ s32 param1;
    /* 0x8 */ s32 param2;
} CondorAkaoCmd;

extern CondorUnit g_CondorUnits[];
extern CondorAkaoCmd g_AkaoCmd;
extern u8 g_CondorUnitSerial[];
extern s32 g_CondorPadHeld;
extern s32 g_CondorPadPressed;
extern s32 g_CondorUiState;
extern s32 g_CondorSubMode;
extern s16 g_CondorCurUnit;
extern s16 g_CondorUnkC428;
extern s16 g_CondorUnkC42C;
extern u16 g_CondorSavedAngle;
extern s16 g_CondorAimAngle;
extern s16 g_CondorFadeMode;
extern s16 g_CondorFadePending0;
extern s16 g_CondorFadePending1;
extern s32 g_CondorAllyCount;
extern s32 g_CondorUnitCost;
extern s32 g_CondorFunds;
extern u8 g_CondorUnkC5DC;
extern s16 g_CondorPreviewAngle;

void AkaoExec(void);
void CondorUpdateUnitCounts(void);

void CondorUpdatePlaceAim(void) {
    CondorUnit* unit;
    s16 ang;
    u16 id;
    s16 serial;

    unit = &g_CondorUnits[g_CondorCurUnit];
    if (g_CondorPadHeld & 0x8000) {
        g_CondorAimAngle -= 32;
        if (g_CondorAimAngle < 0) {
            g_CondorAimAngle = 0;
        }
    }
    if (g_CondorPadHeld & 0x2000) {
        g_CondorAimAngle += 32;
        if (g_CondorAimAngle >= 1025) {
            g_CondorAimAngle = 1024;
        }
    }

    ang = g_CondorAimAngle - 512;
    unit->dir = ang;
    unit->unk36 = ang;
    g_CondorPreviewAngle = ang;

    if (g_CondorPadPressed & 0x20) {
        g_AkaoCmd.cmd = 0x2B;
        g_AkaoCmd.param1 = 0x40;
        g_AkaoCmd.param2 = 1;
        AkaoExec();
        g_CondorFadeMode = 1;
        g_CondorFadePending1 = 1;
        g_CondorFadePending0 = 1;
        g_CondorSubMode = 0;
        g_CondorUnkC42C = 0;
    }

    if (g_CondorPadPressed & 0x40) {
        g_AkaoCmd.cmd = 0x2B;
        g_AkaoCmd.param1 = 0x40;
        g_AkaoCmd.param2 = 4;
        AkaoExec();
        g_CondorFadeMode = 1;
        g_CondorFadePending1 = 1;
        g_CondorFadePending0 = 1;
        g_CondorSubMode = 0;
        g_CondorUnkC42C = 0;
        g_CondorFunds += g_CondorUnitCost;
        g_CondorUnits[g_CondorCurUnit].flags = 0;
        g_CondorAllyCount--;
        id = unit->id;
        serial = g_CondorUnitSerial[id];
        serial--;
        if (serial == 0) {
            serial = 99;
        }
        g_CondorUnitSerial[id] = serial;
        CondorUpdateUnitCounts();
    }
}

void CondorUpdateRotateAim(void) {
    CondorUnit* unit;
    s16 ang;
    u16 savedAng;

    unit = &g_CondorUnits[g_CondorCurUnit];
    if (g_CondorPadHeld & 0x8000) {
        g_CondorAimAngle -= 32;
        if (g_CondorAimAngle < 0) {
            g_CondorAimAngle = 0;
        }
    }
    if (g_CondorPadHeld & 0x2000) {
        g_CondorAimAngle += 32;
        if (g_CondorAimAngle >= 1025) {
            g_CondorAimAngle = 1024;
        }
    }

    ang = g_CondorAimAngle - 512;
    unit->dir = ang;
    unit->unk36 = ang;
    g_CondorPreviewAngle = ang;

    if (g_CondorPadPressed & 0x20) {
        g_AkaoCmd.cmd = 0x2B;
        g_AkaoCmd.param1 = 0x40;
        g_AkaoCmd.param2 = 1;
        AkaoExec();
        g_CondorFadeMode = 1;
        g_CondorFadePending1 = 1;
        g_CondorFadePending0 = 1;
        g_CondorSubMode = 0;
        g_CondorUnkC42C = 0;
        unit->unk14 = g_CondorUnkC5DC;
        g_CondorUiState = 1;
        g_CondorFadeMode = 1;
        g_CondorFadePending1 = 1;
        g_CondorFadePending0 = 1;
        g_CondorCurUnit = -1;
        g_CondorUnkC428 = 1;
    }

    if (g_CondorPadPressed & 0x40) {
        g_AkaoCmd.cmd = 0x2B;
        g_AkaoCmd.param1 = 0x40;
        g_AkaoCmd.param2 = 4;
        AkaoExec();
        savedAng = g_CondorSavedAngle;
        g_CondorFadeMode = 1;
        g_CondorFadePending1 = 1;
        g_CondorFadePending0 = 1;
        g_CondorSubMode = 0;
        g_CondorUnkC42C = 0;
        g_CondorUiState = 1;
        g_CondorFadeMode = 1;
        g_CondorFadePending1 = 1;
        g_CondorFadePending0 = 1;
        g_CondorCurUnit = -1;
        g_CondorUnkC428 = 1;
        unit->dir = savedAng;
        unit->unk36 = savedAng;
    }
}
