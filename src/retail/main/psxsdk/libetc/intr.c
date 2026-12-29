//! PSYQ=3.5
//! GUIDE: PSYQ=4.0
//! SAMPLER: PSYQ=3.3
#include "common.h"
#include "psxsdk/types.h"
#include <libc.h>
#include <libetc.h>

#define INTR_SOURCES 11
#define STACK_WORDS 1024

// setjmp keeps the return address, the stack pointer, the frame pointer, s0-s7 and gp.
typedef int jmp_buf[12];
#define JB_SP 1

typedef struct {
    u_short active;
    u_short inCallback;
    void (*handlers[INTR_SOURCES])(void);
    u_short mask;     // sources with a handler
    u_short oldMask;  // i_mask and d_pcr while the callbacks are stopped
    u_long oldPcr;
    jmp_buf env;
    int stack[STACK_WORDS];
} IntrEnv;

// Functions of the callbacks. startIntr sets the ones of the other objects.
typedef struct {
    char* version;
    void* (*dma)(int ch, void (*func)());
    void* (*set)(int source, void (*func)());
    int (*start)(void);
    int (*stop)(void);
    int (*vsync)(int ch, void (*func)());
    int (*restart)(void);
    IntrEnv* env;
} IntrTable;

static int startIntr(void);
static void trapIntr(void);
static void* setIntr(int source, void (*func)());
static int stopIntr(void);
static int restartIntr(void);
static void memclr(int* mem, int count);

int setjmp(jmp_buf env);
void HookEntryInt(jmp_buf env);
void ResetEntryInt(void);
void ReturnFromException(void);
void EnterCriticalSection(void);
void ExitCriticalSection(void);
void ChangeClearPAD(long clear);
void ChangeClearRCnt(int counter, int clear);
void _96_remove(); // libapi.h has it without the parameter that startIntr passes

extern void* startIntrVSync(void);
extern void* startIntrDMA(void);

static IntrEnv intrEnv = {0};
static IntrTable jtb = {
#ifdef VERSION_SAMPLER
    "$Id: intr.c,v 1.71 1995/08/29 11:01:44 suzu Exp $",
#elif defined(RETAIL_GUIDE)
    "$Id: intr.c,v 1.74 1996/12/04 07:30:16 makoto Exp $",
#else
    "$Id: intr.c,v 1.73 1995/11/10 05:29:40 suzu Exp $",
#endif
    NULL, setIntr, startIntr, stopIntr, NULL, restartIntr, &intrEnv,
};
static IntrTable* jtbp = &jtb;
static volatile u_short* i_reg = (u_short*)0x1F801070;
static volatile u_short* i_mask = (u_short*)0x1F801074;
static volatile u_long* d_pcr = (u_long*)0x1F8010F0;

int ResetCallback(void) { return jtbp->start(); }

void* InterruptCallback(int source, void (*func)()) { return jtbp->set(source, func); }

void* DMACallback(int dma, void (*func)()) { return jtbp->dma(dma, func); }

#ifdef RETAIL_GUIDE // the newer library keeps the first four channels for VSyncCallbacks
#define VSYNC_CHANNEL 4
#else
#define VSYNC_CHANNEL 0
#endif

int VSyncCallback(void (*func)()) { return jtbp->vsync(VSYNC_CHANNEL, func); }

int VSyncCallbacks(int ch, void (*func)()) { return jtbp->vsync(ch, func); }

int StopCallback(void) { return jtbp->stop(); }

int RestartCallback(void) { return jtbp->restart(); }

int CheckCallback(void) { return intrEnv.inCallback; }

u_short GetIntrMask(void) { return *i_mask; }

u_short SetIntrMask(u_short mask) {
    u_short old = *i_mask;

    *i_mask = mask;
    return old;
}

static int startIntr(void) {
    if (intrEnv.active) {
        return 0;
    }
    *i_reg = *i_mask = 0;
    *d_pcr = 0x33333333;
    memclr((int*)&intrEnv, sizeof(intrEnv) / sizeof(int));
    if (setjmp(intrEnv.env)) {
        trapIntr();
    }
    intrEnv.env[JB_SP] = (int)&intrEnv.stack[STACK_WORDS - 20];
    HookEntryInt(intrEnv.env);
    intrEnv.active = 1;
    jtbp->vsync = startIntrVSync();
    jtbp->dma = startIntrDMA();
    _96_remove(jtbp);
    ExitCriticalSection();
    return (int)&intrEnv;
}

// The kernel comes here through setjmp when an interrupt has no other handler.
static void trapIntr(void) {
    static int nintr = 0;
    u_short pending;
    int i;

    if (!intrEnv.active) {
        printf("unexpected interrupt(%04x)\n", *i_reg);
        ReturnFromException();
    }
    intrEnv.inCallback = 1;
    while ((pending = intrEnv.mask & *i_reg & *i_mask) != 0) {
        for (i = 0; pending && i < INTR_SOURCES; i++, pending >>= 1) {
            if (pending & 1) {
                *i_reg = ~(1 << i);
                if (intrEnv.handlers[i]) {
                    intrEnv.handlers[i]();
                }
            }
        }
    }
    if (*i_reg & *i_mask) {
        if (nintr++ > 2048) {
            printf("intr timeout(%04x:%04x)\n", *i_reg, *i_mask);
            nintr = 0;
            *i_reg = 0;
        }
    } else {
        nintr = 0;
    }
    intrEnv.inCallback = 0;
    ReturnFromException();
}

static void* setIntr(int source, void (*func)()) {
    void (*old)() = intrEnv.handlers[source];
    int mask;

    if (func != old && intrEnv.active) {
        mask = *i_mask;
        *i_mask = 0;
        if (func) {
            intrEnv.handlers[source] = func;
            mask |= 1 << source;
            intrEnv.mask |= 1 << source;
        } else {
            intrEnv.handlers[source] = NULL;
            mask &= ~(1 << source);
            intrEnv.mask &= ~(1 << source);
        }
        if (source == 0) {
            ChangeClearPAD(func == NULL);
            ChangeClearRCnt(3, func == NULL);
        }
        if (source == 4) {
            ChangeClearRCnt(0, func == NULL);
        }
        if (source == 5) {
            ChangeClearRCnt(1, func == NULL);
        }
        if (source == 6) {
            ChangeClearRCnt(2, func == NULL);
        }
        *i_mask = mask;
    }
    return old;
}

static int stopIntr(void) {
    if (!intrEnv.active) {
        return 0;
    }
    EnterCriticalSection();
    intrEnv.oldMask = *i_mask;
    intrEnv.oldPcr = *d_pcr;
    *i_reg = *i_mask = 0;
    *d_pcr &= 0x77777777;
    ResetEntryInt();
    intrEnv.active = 0;
    return (int)&intrEnv;
}

static int restartIntr(void) {
    if (intrEnv.active) {
        return 0;
    }
    HookEntryInt(intrEnv.env);
    intrEnv.active = 1;
    *i_mask = intrEnv.oldMask;
    *d_pcr = intrEnv.oldPcr;
    ExitCriticalSection();
    return (int)&intrEnv;
}

static void memclr(int* mem, int count) {
    while (count--) {
        *mem++ = 0;
    }
}
