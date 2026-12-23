//! PSYQ=3.3

#include <common.h>
#include <libgte.h>

extern u16 g_CondorScrollX;
extern u16 g_CondorScrollY;
extern VECTOR g_CondorBgTrans;

void CondorScrollStep(u32 pad) {
    if (pad & 0x1000) {
        g_CondorScrollY--;
        if (g_CondorScrollY > 0x8000) {
            g_CondorScrollY = 0;
        } else {
            g_CondorBgTrans.vy++;
        }
    }

    if (pad & 0x4000) {
        g_CondorScrollY++;
        if (g_CondorScrollY >= 805) {
            g_CondorScrollY = 804;
        } else {
            g_CondorBgTrans.vy--;
        }
    }

    if (pad & 0x8000) {
        g_CondorScrollX--;
        if (g_CondorScrollX > 0x8000) {
            g_CondorScrollX = 0;
            g_CondorBgTrans.vx &= ~7;
        } else {
            g_CondorBgTrans.vx++;
        }
    }

    if (pad & 0x2000) {
        g_CondorScrollX++;
        if (g_CondorScrollX >= 193) {
            g_CondorScrollX = 192;
            g_CondorBgTrans.vx &= ~7;
        } else {
            g_CondorBgTrans.vx--;
        }
    }
}
