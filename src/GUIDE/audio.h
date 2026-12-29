#ifndef GUIDE_AUDIO_H
#define GUIDE_AUDIO_H

#include "guide.h"

typedef struct {
    s32 headerOffset, headerSize;
    s32 bodyOffset, bodySize, transferSize;
    s32 tailOffset, tailSize, tailTransferSize;
    s32 sequenceOffset;
} GuideAudioFiles;

void GuideBeginBank(GuideAudioFiles* files);
void GuideTransferBank(GuideAudioFiles* files);

#endif
