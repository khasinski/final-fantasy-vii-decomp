//! PSYQ=4.0 COMM=true
#include "pad_driver.h"
#include <kernel.h>

s32 g_PadActive = 0;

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

// The linker places the chain link immediately before the handlers. Combining them into one C object
// makes PsyQ reuse the handler base for the first store instead of loading the link address separately.
static s32 s_NextInterrupt;
static GuideInterruptHandlers s_PadHandlers;
#define PAD_INTERRUPT ((GuideInterrupt*)((u32)&s_PadHandlers - sizeof(s_NextInterrupt)))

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
