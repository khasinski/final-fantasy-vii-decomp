//! PSYQ=4.0 G=8 COMM=true
#include "guide.h"
#include <libgpu.h>
#include <libsnd.h>

s16 g_GuideVab, g_GuideAudioState;
extern char g_SequenceTable[];
void SsInit(void);
s16 SsUtGetReverbType(void);

// Each layer can use the TIM coordinates or a replacement top left corner.
void GuideLoadTim(u_long* data, s32 x, s32 y, s32 clutX, s32 clutY) {
    TIM_IMAGE tim;
    RECT rect;

    OpenTIM(data);
    ReadTIM(&tim);
    if (clutX == -1) {
        rect = *tim.crect;
    } else {
        setRECT(&rect, clutX, clutY, tim.crect->w, tim.crect->h);
    }
    LoadImage(&rect, tim.caddr);
    if (x == -1) {
        rect = *tim.prect;
    } else {
        setRECT(&rect, x, y, tim.prect->w, tim.prect->h);
    }
    LoadImage(&rect, tim.paddr);
}

void GuidePlayProgram16(void) { SsUtKeyOn(g_GuideVab, 16, 0, 60, 0, 127, 127); }

void GuideInitAudio(void) {
    SsSetMVol(0, 0);
    SsInit();
    SsSetTableSize(g_SequenceTable, 4, 4);
    SsSetTickMode(SS_TICK60);
    g_GuideAudioState = -1;
}

void GuideEnableReverb(s16 left, s16 right) {
    if (SsUtGetReverbType()) {
        SsUtSetReverbDepth(left, right);
        SsUtReverbOn();
    }
}
