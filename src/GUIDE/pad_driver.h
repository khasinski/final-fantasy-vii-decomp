#ifndef GUIDE_PAD_DRIVER_H
#define GUIDE_PAD_DRIVER_H

#include "frame.h"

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

void SysEnqIntRP(s32 priority, GuideInterrupt* interrupt);
void SysDeqIntRP(s32 priority, GuideInterrupt* interrupt);

#endif
