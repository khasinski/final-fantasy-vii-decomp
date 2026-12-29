//! PSYQ=4.0 G=8 COMM=true O=1 CC1=2.6.3
#include "voice.h"
#include <libcd.h>
#include <libsnd.h>

void GuideStopVoice(void) {
    if (g_VoiceState) {
        SsSetSerialAttr(0, 0, 1);
        SsSetSerialVol(0, 0, 0);
        CdSync(0, NULL);
        CdControlB(CdlPause, NULL, NULL);
        CdSync(0, NULL);
    }
    g_VoiceState = VOICE_STOPPED;
}

// The caption grows from nothing at the start and shrinks again at the end.
void GuideScaleCaption(void) {
    s32 i;
    s32 scale;
    u32 left;

    for (i = 0; i < g_CaptionSprites; i++) {
        left = g_CountdownA;
        if (left <= g_VoiceEnd) {
            if (g_VoiceEnd - left < g_VoiceFadeIn) {
                scale = 4096 / g_VoiceFadeIn * (g_VoiceEnd - left);
            } else if (left < g_VoiceFadeOut) {
                scale = 4096 / g_VoiceFadeOut * left;
            } else {
                scale = 4096;
            }
            g_VoiceSprites[i].scaleX = g_VoiceSprites[i].scaleY = scale;
        } else {
            GuideStopVoice();
        }
    }
}

s32 GuideCaptionPhase(void) {
    s32 phase;

    if (g_VoiceEnd - g_CountdownA < g_VoiceFadeIn) {
        phase = -1;
    } else {
        phase = g_CountdownA < g_VoiceFadeOut;
    }
    return phase;
}
