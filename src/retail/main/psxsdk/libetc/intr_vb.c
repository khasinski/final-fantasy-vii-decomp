//! PSYQ=3.5
//! GUIDE: PSYQ=4.0
//! SAMPLER: PSYQ=3.3
#include "common.h"
#include "psxsdk/types.h"
#include <libetc.h>

static void (*cbIntrVSync[8])(void) = {0};
volatile int Vcount = 0;
static volatile u_long* t1_mode = (u_long*)0x1F801114;

static void trapIntrVSync(void);
static void* setIntrVSync(int ch, void (*func)(void));
static void memclr(int* mem, int count);

void* startIntrVSync(void) {
    *t1_mode = 0x107; // count horizontal blanks
    Vcount = 0;
    memclr((int*)cbIntrVSync, LEN(cbIntrVSync));
    InterruptCallback(0, trapIntrVSync);
    return setIntrVSync;
}

static void trapIntrVSync(void) {
    int i;

    Vcount++;
    for (i = 0; i < LEN(cbIntrVSync); i++) {
        if (cbIntrVSync[i]) {
            cbIntrVSync[i]();
        }
    }
}

static void* setIntrVSync(int ch, void (*func)(void)) {
    void (*old)(void) = cbIntrVSync[ch];

    if (func != old) {
        cbIntrVSync[ch] = func;
    }
    return old;
}

static void memclr(int* mem, int count) {
    while (count--) {
        *mem++ = 0;
    }
}
