//! PSYQ=4.0 COMM=true
#include "frame.h"
#include <kernel.h>

s32 g_PadActive = 0;
void GuidePatchPadDriver(void);
s32 GuideInstallPadHandler(void);
s32 GuideRemovePadHandler(void);
void GuideEnablePadIrq(void);
void GuideDisablePadIrq(void);
void ChangeClearPAD(s32 mode);
void BiosPadInit(GuidePadPacket* first, s32 size1, GuidePadPacket* second, s32 size2);
void BiosInitPad(GuidePadPacket* first, s32 size1, GuidePadPacket* second, s32 size2);
void BiosStartPad(void);
void BiosStopPad(void);

void GuideSetPadActive(s32 value) { g_PadActive = value; }
s32 GuideGetPadActive(void) { return g_PadActive; }

static inline void PreparePad(void) {
    EnterCriticalSection();
    GuidePatchPadDriver();
    ExitCriticalSection();
    ChangeClearPAD(0);
    GuideInstallPadHandler();
}

void GuideBindPadState(GuidePadPacket* first, s32 size1, GuidePadPacket* second, s32 size2) {
    PreparePad();
    BiosPadInit(first, size1, second, size2);
    g_PadActive = 1;
}

void GuideBindPads(GuidePadPacket* first, s32 size1, GuidePadPacket* second, s32 size2) {
    PreparePad();
    BiosInitPad(first, size1, second, size2);
    g_PadActive = 1;
}

void GuideStartPads(void) {
    BiosStartPad();
    ChangeClearPAD(0);
    GuideEnablePadIrq();
}

void GuideStopPads(void) {
    GuideDisablePadIrq();
    BiosStopPad();
    GuideRemovePadHandler();
}

static volatile u16* s_PadPort = (u16*)0x1F801040;
static volatile s32* s_Interrupts = (s32*)0x1F801070;

typedef struct {
    s32 (*handle)(void); // runs when check returns nonzero
    s32 (*check)(void);
    s32 unused;
} GuideInterruptHandlers;

// An entry in the interrupt chain of the kernel.
typedef struct {
    s32 next;
    GuideInterruptHandlers handlers;
} GuideInterrupt;

// The two parts of one entry are separate variables. The kernel gets the address of the word before the handlers.
static s32 s_NextInterrupt;
static GuideInterruptHandlers s_PadHandlers;
#define PAD_INTERRUPT ((GuideInterrupt*)((s32*)&s_PadHandlers - 1))

void SysEnqIntRP(s32 priority, GuideInterrupt* interrupt);
void SysDeqIntRP(s32 priority, GuideInterrupt* interrupt);

static s32 ResetPadPort(void);
static s32 IsVBlank(void);

s32 GuideInstallPadHandler(void) {
    EnterCriticalSection();
    s_PadHandlers.handle = ResetPadPort;
    s_PadHandlers.check = IsVBlank;
    s_NextInterrupt = 0;
    s_PadHandlers.unused = 0;
    SysDeqIntRP(1, PAD_INTERRUPT);
    SysEnqIntRP(1, PAD_INTERRUPT);
    ExitCriticalSection();
    return 1;
}

s32 GuideRemovePadHandler(void) {
    EnterCriticalSection();
    SysDeqIntRP(1, PAD_INTERRUPT);
    ExitCriticalSection();
    return 1;
}

static inline void Wait(volatile s32 left) {
    while (--left != -1) {
    }
}

static s32 ResetPadPort(void) {
    s_PadPort[5] = 0;
    Wait(10);
    return 0;
}

static s32 IsVBlank(void) {
    if (!(s_Interrupts[1] & 1) || !(s_Interrupts[0] & 1)) {
        return 0;
    }
    return 1;
}
