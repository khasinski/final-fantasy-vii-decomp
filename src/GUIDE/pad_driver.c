//! PSYQ=4.0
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
