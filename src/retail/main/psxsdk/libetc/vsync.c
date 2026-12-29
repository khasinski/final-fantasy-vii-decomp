//! PSYQ=3.3
//! GUIDE: PSYQ=4.0
#include "common.h"
#include "psxsdk/types.h"
#include <libapi.h>
#include <libc.h>
#include <libetc.h>

static volatile u_long* gp1 = (u_long*)0x1F801814;
static volatile u_long* t1_count = (u_long*)0x1F801110; // horizontal blanks
static int Hcount = 0;                                  // t1_count at the last VSync

extern volatile int Vcount;

#ifdef RETAIL_GUIDE
#define GPU_INTERLACED 0x400000 // the display is interlaced
#else
#define GPU_INTERLACED 0x80000 // the display has 480 lines
#endif

static void v_wait(int count, int timeout);

int VSync(int mode) {
    static int pre_vcount = 0;
    int status = *gp1;
    int elapsed = (*t1_count - Hcount) & 0xFFFF;

    if (mode < 0) {
        return Vcount;
    }
    if (mode == 1) {
        return elapsed;
    }
    v_wait(mode > 0 ? pre_vcount - (1 - mode) : pre_vcount, mode > 0 ? mode - 1 : 0);
    status = *gp1;
    v_wait(Vcount + 1, 1);
    if ((status & GPU_INTERLACED) && (int)(status ^ *gp1) >= 0) {
        // Interlaced: wait until the other field is drawn.
        do {
        } while (!((status ^ *gp1) & 0x80000000));
    }
    pre_vcount = Vcount;
    Hcount = *t1_count;
    return elapsed;
}

static void v_wait(int count, int timeout) {
    volatile int polls = timeout << 15;

    while (Vcount < count) {
        if (polls-- == 0) {
            puts("VSync: timeout\n");
            ChangeClearPAD(0);
            ChangeClearRCnt(3, 0);
            return;
        }
    }
}
