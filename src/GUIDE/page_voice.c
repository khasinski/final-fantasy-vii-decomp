//! PSYQ=4.0 G=8 COMM=true O=1 CC1=2.6.3
#include "voice.h"

void GuidePlayVoiceAtOnce(GuideVoice* voice, s32 automatic) {
    GuidePlayVoice(voice, automatic);
    g_CountdownA = voice->duration + g_VoiceFadeOut;
    GuideScaleCaption();
}

void GuideKeepVoice(void) { g_VoiceKept = 1; }

void GuideResetVoice(void) { g_VoiceKept = 0; }

void GuideUpdateVoice(GuidePage* page) {
    if (g_Input1 == 0x10 && !g_VoiceKept) {
        if (!g_VoiceState && page->voices) {
            GuidePlayVoice(&page->voices[g_PageFlags], 0);
        } else {
            GuideStopVoice();
        }
    } else if (g_VoiceAutomatic && g_Input1 & 0x8A0 && !g_VoiceKept && g_VoiceState == VOICE_PLAYING) {
        GuideStopVoice();
        g_Input1 = 0;
    }
    if (page != GuideRequestedPage() || g_PageFlags != g_VoiceSelection) {
        GuideStopVoice();
    }
    if (g_VoiceState == VOICE_PLAYING) {
        GuideScaleCaption();
    }
}

void GuideDrawVoice(GuidePage* page) {
    s32 i;

    if (g_VoiceState == VOICE_PLAYING && g_CountdownA <= g_VoiceEnd) {
        for (i = 0; i < g_CaptionSprites; i++) {
            GsSortSprite(&g_VoiceSprites[i], &g_OrderingTables[g_Buffer], 0);
        }
    }
}

GuideVoice* GuideCurrentVoice(void) {
    if (g_VoiceState == VOICE_PLAYING) {
        return g_Voice;
    }
    return NULL;
}

s32 GuideVoiceState(void) { return g_VoiceState; }

void GuidePrepareVoice(GuideVoice* voice) {
    if (voice->file) {
        g_VoiceState = VOICE_SEEKING;
        GuideSeekVoice(voice->file);
    }
}
