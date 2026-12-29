//! PSYQ=4.0 G=8 COMM=true O=1 CC1=2.6.3
#include "voice.h"

s32 g_FontX, g_FontY;
s32 g_CaptionX, g_CaptionY, g_CaptionCenter;

extern s32 g_Width, g_Height;

s32 GuideReadClock(void);
void GuidePlayFile(s32 file, s32 channel, s32 mode);
void GuideClearCaption(s32 columns, s32 rows);
void GuideMeasureText(u8* text, s32* columns, s32* rows);
void GuidePutText(s32 x, s32 y, s32 color, s32 shade, u8* text);

// Starts a voice and shows its caption, or stops the voice that plays.
void GuidePlayVoice(GuideVoice* voice, s32 automatic) {
    s32 columns;
    s32 rows;
    s32 width;
    s32 height;
    s32 i;

    if (g_VoiceState == VOICE_PLAYING) {
        GuideStopVoice();
        return;
    }
    g_VoiceState = VOICE_PLAYING;
    g_VoiceAutomatic = automatic;
    g_Voice = voice;
    g_VoiceSelection = g_PageFlags;
    GuideMeasureText(voice->caption, &columns, &rows);
    GuideClearCaption((columns + 1) / 2, rows);
    GuidePutText(g_FontX + 6, g_FontY + 8, 14, 1, voice->caption);
    width = columns * 8 + 40;
    height = rows * 16 + 16;
    g_CaptionSprites = (width + 255) / 256;
    for (i = 0; i < g_CaptionSprites; i++) {
        RECT rect; // unused, but it takes up room on the stack

        g_VoiceSprites[i].attribute = 0x40000040;
        g_VoiceSprites[i].width = i == g_CaptionSprites - 1 ? width % 256 : 256;
        g_VoiceSprites[i].height = rows * 16 + 16;
        g_VoiceSprites[i].u = 0;
        g_VoiceSprites[i].v = g_FontY;
        g_VoiceSprites[i].clutX = 256;
        g_VoiceSprites[i].clutY = 510;
        g_VoiceSprites[i].r = g_VoiceSprites[i].g = g_VoiceSprites[i].b = 128;
        g_VoiceSprites[i].tpage = i + 14;
        g_VoiceSprites[i].scaleX = 4096;
        g_VoiceSprites[i].scaleY = 4096;
        g_VoiceSprites[i].rotate = 0;
        g_VoiceSprites[i].centerX = -i * 256 + (g_CaptionCenter - g_CaptionX);
        g_VoiceSprites[i].x =
            -g_Width / 2 + g_CaptionX + i * 256 + g_VoiceSprites[i].centerX - (g_CaptionCenter - g_CaptionX);
        if (g_CaptionY + (height >> 1) > g_Height - 8) {
            g_VoiceSprites[i].y = g_Height / 2 - height - 8;
        } else {
            g_VoiceSprites[i].y = g_CaptionY - (height >> 1) - g_Height / 2 - 8;
        }
        g_VoiceSprites[i].centerY = g_CaptionY - g_VoiceSprites[i].y - g_Height / 2 + 8;
        g_VoiceSprites[i].y += g_VoiceSprites[i].centerY;
    }
    GuideReadClock();
    if (voice->file) {
        GuidePlayFile(voice->file, voice->channel, 1);
    }
    GuideReadClock();
    g_CountdownA = g_VoiceEnd = voice->duration + g_VoiceFadeIn + g_VoiceFadeOut;
    GuideScaleCaption();
}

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
