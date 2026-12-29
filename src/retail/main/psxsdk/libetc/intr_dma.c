//! PSYQ=3.3
//! GUIDE: PSYQ=4.0
#include "common.h"
#include "psxsdk/types.h"
#include <libc.h>
#include <libetc.h>

#define DMA_CHANNELS 7
#define ICR_KEEP 0xFFFFFF // without the flags, writing a flag back clears it
#define ICR_ENABLE 0x800000
#define PENDING(icr) (((icr) >> 24) & 0x7F)

typedef struct {
    u_long madr;
    u_long bcr;
    u_long chcr;
    u_long pad; // no register, the next channel starts behind it
} DmaChannel;

static volatile u_long* d_icr = (u_long*)0x1F8010F4;
static void (*cbIntrDMA[8])(void) = {0};
static volatile DmaChannel* madr_top = (DmaChannel*)0x1F801080;

static void trapIntrDMA(void);
static void* setIntrDMA(int ch, void (*func)(void));
static void memclr(int* mem, int count);

void* startIntrDMA(void) {
    memclr((int*)cbIntrDMA, LEN(cbIntrDMA));
    *d_icr = 0;
    InterruptCallback(3, trapIntrDMA);
    return setIntrDMA;
}

static void trapIntrDMA(void) {
    u_long pending;
    int i;

    while ((pending = PENDING(*d_icr)) != 0) {
        for (i = 0; pending && i < DMA_CHANNELS; i++, pending >>= 1) {
            if (pending & 1) {
                *d_icr &= (1 << (i + 24)) | ICR_KEEP;
                if (cbIntrDMA[i]) {
                    cbIntrDMA[i]();
                }
            }
        }
    }
    if ((*d_icr & 0xFF000000) == 0x80000000 || (*d_icr & 0x8000)) {
        printf("DMA bus error: code=%08x\n", *d_icr);
        for (i = 0; i < DMA_CHANNELS; i++) {
            printf("MADR[%d]=%08x\n", i, madr_top[i].madr);
        }
    }
}

static void* setIntrDMA(int ch, void (*func)(void)) {
    void (*old)(void) = cbIntrDMA[ch];

    if (func != old) {
        if (func) {
            cbIntrDMA[ch] = func;
            *d_icr = (*d_icr & ICR_KEEP) | ICR_ENABLE | (1 << (ch + 16));
        } else {
            cbIntrDMA[ch] = NULL;
            *d_icr = ((*d_icr & ICR_KEEP) | ICR_ENABLE) & ~(1 << (ch + 16));
        }
    }
    return old;
}

static void memclr(int* mem, int count) {
    while (count--) {
        *mem++ = 0;
    }
}
