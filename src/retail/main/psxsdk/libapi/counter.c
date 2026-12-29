//! PSYQ=3.5
//! GUIDE: PSYQ=4.0
//! SAMPLER: PSYQ=4.0 CC1=2.6.3 CPU=4000 SCHEDULE=first
#include "counter_private.h"

// Bits of the mode register
#define COUNTER_GATE 0x001
#define COUNTER_RESET 0x008 // back to 0 at the target
#define COUNTER_INTR 0x040  // interrupt at the target
#define COUNTER_REPEAT 0x010
#define COUNTER_EXTERNAL 0x100 // dots or horizontal blanks
#define COUNTER_DIVIDE8 0x200  // counter 2: system clock / 8

#ifdef VERSION_SAMPLER
// In the Sampler, keeping only the first scheduling pass puts both timer stores
// before the counter index test. The separate interrupt routines share this data.
u_long* LIBAPI_COUNTER_intc = (u_long*)0x1F801070;
RootCounter* LIBAPI_COUNTER_timer = (RootCounter*)0x1F801100;
u_long LIBAPI_COUNTER_rcntmask[] = {0x10, 0x20, 0x40, 0x01};
#define timer ((volatile RootCounter*)LIBAPI_COUNTER_timer)
#else
static volatile u_long* intc = (u_long*)0x1F801070; // status and mask of the interrupts
static volatile RootCounter* timer = (RootCounter*)0x1F801100;
static u_long rcntmask[] = {0x10, 0x20, 0x40, 0x01};
#endif

long SetRCnt(unsigned long spec, unsigned short target, long flags) {
    int i = spec & 0xFFFF;
    int mode = COUNTER_INTR | COUNTER_RESET;

    if (i >= COUNTERS) {
        return 0;
    }
    timer[i].mode = 0;
    timer[i].target = target;
    if (i < 2u) {
        if (flags & 0x10) {
            mode = COUNTER_INTR | COUNTER_RESET | COUNTER_GATE;
        }
        if (!(flags & 1)) {
            mode |= COUNTER_EXTERNAL;
        }
    } else if (i == 2) {
        if (!(flags & 1)) {
            mode = COUNTER_DIVIDE8 | COUNTER_INTR | COUNTER_RESET;
        }
    }
    if (flags & 0x1000) {
        mode |= COUNTER_REPEAT;
    }
    timer[i].mode = mode;
    return 1;
}

long GetRCnt(unsigned long spec) {
    int i = spec & 0xFFFF;

    if (i >= COUNTERS) {
        return 0;
    }
    return timer[i].count;
}

#ifndef VERSION_SAMPLER
long StartRCnt(unsigned long spec) {
    int i = spec & 0xFFFF;

    intc[1] |= rcntmask[i];
    return i < COUNTERS;
}

long StopRCnt(unsigned long spec) {
    int i = spec & 0xFFFF;

    intc[1] &= ~rcntmask[i];
    return 1;
}

long ResetRCnt(unsigned long spec) {
    int i = spec & 0xFFFF;

    if (i >= COUNTERS) {
        return 0;
    }
    timer[i].count = 0;
    return 1;
}
#endif
