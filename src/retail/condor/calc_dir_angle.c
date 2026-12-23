//! PSYQ=3.3

#include <common.h>
#include <libgte.h>

extern s32 g_CondorStepX;
extern s32 g_CondorStepY;
extern s32 g_CondorDeltaX;
extern s32 g_CondorDeltaY;
extern s32 g_CondorScratchA;
extern s32 g_CondorScratchB;
extern s32 g_CondorNegX;
extern s32 g_CondorNegY;

s16 CondorVecToAngle(SVECTOR* vec);

s16 CondorCalcDirAngle(SVECTOR* from, SVECTOR* to) {
    SVECTOR vec;
    s32 x0;
    s32 y0;
    s32 y1;

    x0 = from->vx;
    g_CondorDeltaX = to->vx - x0;
    y0 = from->vy + 0x4000;
    y1 = to->vy + 0x4000;

    g_CondorScratchB = 0;
    g_CondorScratchA = 0;
    g_CondorNegY = 0;
    g_CondorNegX = 0;

    if (g_CondorDeltaX < 0) {
        g_CondorNegX = 1;
        g_CondorDeltaX = -g_CondorDeltaX;
    }

    g_CondorDeltaY = y1 - y0;
    if (g_CondorDeltaY < 0) {
        g_CondorNegY = 1;
        g_CondorDeltaY = -g_CondorDeltaY;
    }

    if (g_CondorDeltaX >= g_CondorDeltaY) {
        g_CondorStepX = 0x100;
        if ((g_CondorDeltaY << 8) == 0) {
            g_CondorStepY = 1;
        } else {
            g_CondorStepY = (g_CondorDeltaY << 8) / g_CondorDeltaX;
        }
        if (g_CondorStepY == 0) {
            g_CondorStepY = 1;
        }
    } else {
        g_CondorStepY = 0x100;
        if ((g_CondorDeltaX << 8) == 0) {
            g_CondorStepX = 1;
        } else {
            g_CondorStepX = (g_CondorDeltaX << 8) / g_CondorDeltaY;
        }
        if (g_CondorStepX == 0) {
            g_CondorStepX = 1;
        }
    }

    if (g_CondorNegX != 0) {
        g_CondorStepX = -g_CondorStepX;
    }
    if (g_CondorNegY != 0) {
        g_CondorStepY = -g_CondorStepY;
    }

    vec.vx = g_CondorStepX;
    vec.vy = g_CondorStepY;
    vec.vz = 0;
    return CondorVecToAngle(&vec);
}
