//! PSYQ=3.3

#include <common.h>

extern s32 g_CondorLineStepX;
extern s32 g_CondorLineStepY;
extern s32 g_CondorLineStepAbsX;
extern s32 g_CondorLineStepAbsY;
extern s32 g_CondorLineDx;
extern s32 g_CondorLineDy;
extern s32 g_CondorLineErrX;
extern s32 g_CondorLineErrY;
extern s32 g_CondorLineSignX;
extern s32 g_CondorLineSignY;
extern s32 g_CondorAutoPad;
extern s32 g_CondorAutoMoveActive;

void CondorProcessCursorPad(s32 pad);

void CondorStepAutoCursor(void) {
    g_CondorAutoPad = 0;
    g_CondorLineErrX += g_CondorLineStepAbsX;
    g_CondorLineErrY += g_CondorLineStepAbsY;

    if (g_CondorLineStepAbsX == 0) {
        g_CondorLineDx = 0;
    } else if ((g_CondorLineErrX & 0xFF00) != 0) {
        if (g_CondorLineSignX != 0) {
            g_CondorAutoPad = 0x8000;
        } else {
            g_CondorAutoPad = 0x2000;
        }
        if (g_CondorLineDx != 0) {
            g_CondorLineDx--;
        } else {
            g_CondorLineErrX = 0;
            g_CondorLineStepAbsX = 0;
        }
    }

    if (g_CondorLineStepAbsY == 0) {
        g_CondorLineDy = 0;
    } else if ((g_CondorLineErrY & 0xFF00) != 0) {
        if (g_CondorLineSignY != 0) {
            g_CondorAutoPad |= 0x1000;
        } else {
            g_CondorAutoPad |= 0x4000;
        }
        if (g_CondorLineDy != 0) {
            g_CondorLineDy--;
        } else {
            g_CondorLineErrY = 0;
            g_CondorLineStepAbsY = 0;
        }
    }

    g_CondorLineErrX &= 0xFF;
    g_CondorLineErrY &= 0xFF;
    CondorProcessCursorPad(g_CondorAutoPad);

    if (((g_CondorLineDx | g_CondorLineDy) & 0xFFFF) == 0) {
        g_CondorAutoMoveActive = 0;
    }
}

void CondorInitLineStep(s32 x0, s32 y0, s32 x1, s32 y1) {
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
