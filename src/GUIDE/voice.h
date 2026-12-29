#ifndef GUIDE_VOICE_H
#define GUIDE_VOICE_H

#include "anim.h"

enum { VOICE_SEEKING = -1, VOICE_STOPPED, VOICE_PLAYING };

s32 g_VoiceFadeIn, g_VoiceFadeOut;
s32 g_CaptionSprites;
s32 g_VoiceSelection;
s32 g_VoiceState;
s32 g_VoiceKept;
s32 g_VoiceAutomatic;
u32 g_VoiceEnd;
GuideVoice* g_Voice;

extern GuideSprite g_VoiceSprites[];
extern u32 g_CountdownA;
extern u16 g_PageFlags;
extern u16 g_Input1;

void GuideSeekVoice(char* name);
s32 GuidePlayFile(char* name, s16 channel, s32 seek);
void GuideClearCaption(s32 columns, s32 rows);

s32 GuideVoiceState(void);
void GuideStopVoice(void);
void GuideScaleCaption(void);
void GuidePlayVoice(GuideVoice* voice, s32 automatic);

#endif
