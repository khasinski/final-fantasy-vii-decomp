#ifndef GUIDE_VOICE_H
#define GUIDE_VOICE_H

#include "guide.h"
#include <libgpu.h>
#include <libgs.h>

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
extern GsOT g_OrderingTables[2];
extern u32 g_CountdownA;
extern u16 g_PageFlags;
extern u16 g_Input1;
extern s32 g_Buffer;

void GuideSeekVoice(s32 file);
void GsSortSprite(GuideSprite* sprite, GsOT* table, u16 depth);

void GuideStopVoice(void);
void GuideScaleCaption(void);
void GuidePlayVoice(GuideVoice* voice, s32 automatic);

#endif
