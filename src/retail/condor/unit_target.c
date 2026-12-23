//! PSYQ=3.3

#include <common.h>

typedef struct {
    /* 0x00 */ u8 pad00[0x26];
    /* 0x26 */ u16 targetX;
    /* 0x28 */ u16 targetY;
    /* 0x2A */ u8 pad2A[0x0A];
    /* 0x34 */ s16 dir;
    /* 0x36 */ s16 pad36;
    /* 0x38 */ s16 unk38;
    /* 0x3A */ u8 pad3A[0x0E];
    /* 0x48 */ s16 x;
    /* 0x4A */ s16 y;
    /* 0x4C */ u8 pad4C[0x0C];
    /* 0x58 */ s16 vel[3];
    /* 0x5E */ u8 pad5E[0x1A];
} CondorUnit;

extern u16 g_CondorCursor[2];
extern s16 g_CondorCurUnit;
extern s16 g_CondorMenuCursor;
extern u8 g_CondorCmdCount;
extern u8 g_CondorCmd0;
extern u8 g_CondorCmd1;
extern u8 g_CondorCmd2;
extern s32 g_CondorLineStepX;
extern s32 g_CondorLineStepY;
extern s32 g_CondorLineDx;
extern s32 g_CondorLineDy;
extern s32 g_CondorLineErrX;
extern s32 g_CondorLineErrY;
extern s32 g_CondorLineSignX;
extern s32 g_CondorLineSignY;

void CondorExecUnitCmd(s32 unitIdx);
s16 CondorDirToAngle(s16* vel);

void CondorDispatchUnitCmd(void) {
    u8 cmd;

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
    switch (cmd) {
    case 0:
    case 1:
    case 2:
        break;
    case 3:
        CondorExecUnitCmd(g_CondorCurUnit);
        break;
    case 4:
    case 5:
    case 6:
        break;
    }
}

static inline void CondorInitLineStepInline(s32 x0, s32 y0, s32 x1, s32 y1) {
    g_CondorLineErrY = 0;
    g_CondorLineErrX = 0;
    g_CondorLineSignY = 0;
    g_CondorLineSignX = 0;
    x1 -= x0;
    g_CondorLineDx = x1;
    if (x1 < 0) {
        g_CondorLineSignX = 1;
        g_CondorLineDx = -x1;
    }
    y0 = y1 - y0;
    g_CondorLineDy = y0;
    if (y0 < 0) {
        g_CondorLineSignY = 1;
        g_CondorLineDy = -y0;
    }
    if (g_CondorLineDx >= g_CondorLineDy) {
        g_CondorLineStepX = 0x100;
        if ((g_CondorLineDy << 8) == 0) {
            g_CondorLineStepY = 1;
        } else {
            g_CondorLineStepY = (g_CondorLineDy << 8) / g_CondorLineDx;
        }
        if (g_CondorLineStepY == 0) {
            g_CondorLineStepY = 1;
        }
    } else {
        g_CondorLineStepY = 0x100;
        if ((g_CondorLineDx << 8) == 0) {
            g_CondorLineStepX = 1;
        } else {
            g_CondorLineStepX = (g_CondorLineDx << 8) / g_CondorLineDy;
        }
        if (g_CondorLineStepX == 0) {
            g_CondorLineStepX = 1;
        }
    }
    if (g_CondorLineSignX != 0) {
        g_CondorLineStepX = -g_CondorLineStepX;
    }
    if (g_CondorLineSignY != 0) {
        g_CondorLineStepY = -g_CondorLineStepY;
    }
}

void CondorSetUnitTarget(CondorUnit* unit) {
    unit->vel[0] = 0;
    unit->vel[1] = 0;
    unit->vel[2] = 0;
    unit->targetX = g_CondorCursor[0];
    unit->targetY = g_CondorCursor[1];
    CondorInitLineStepInline(unit->x, unit->y, unit->targetX, unit->targetY);
    unit->vel[0] = g_CondorLineStepX;
    unit->vel[1] = g_CondorLineStepY;
    unit->dir = CondorDirToAngle(unit->vel);
    unit->unk38 = 0;
}
