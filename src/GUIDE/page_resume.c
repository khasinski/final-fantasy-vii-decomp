//! PSYQ=4.0 O=1 CC1=2.6.3
#include "guide.h"

extern s32 g_Resuming;
extern s32 g_ResumeCount;
extern s32** g_ResumeFields;

s32 GuideIsResuming(void) { return g_Resuming; }

void GuideSetResumeFields(s32 count, s32** fields) {
    g_ResumeCount = count;
    if (count > 16) {
        g_ResumeCount = 16;
    }
    g_ResumeFields = fields;
}
