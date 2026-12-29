#ifndef GUIDE_AUDIO_H
#define GUIDE_AUDIO_H

#include "guide.h"

typedef struct {
    s32 headerOffset, headerSize;
    s32 bodyOffset, bodySize, transferSize;
    s32 tailOffset, tailSize, tailTransferSize;
    s32 sequenceOffset;
} GuideAudioFiles;

s16 GuideOpenSequence(u8* data, s16 vab);
void GuideStopSequence(s16 sequence);
void GuideFlushVoices(void);
void GuideBeginBank(GuideAudioFiles* files);
void GuideTransferBank(GuideAudioFiles* files);
void GuidePlaySequence(s16 seq, u8 left, u8 right);

#endif
