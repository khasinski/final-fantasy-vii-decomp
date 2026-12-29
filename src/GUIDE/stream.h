#ifndef GUIDE_STREAM_H
#define GUIDE_STREAM_H

#include "guide.h"

// A part of the film and the place on the screen where it goes. All values are pixels.
typedef struct {
    s16 x, y, width, height;
    s16 screenX, screenY;
    s16 visible;
} GuideStreamPart;

void GuideOpenStream(char* path, s32 start, s32 end, s32 rgb24, u8* buffer, s32 skipButtons, GuideStreamPart* parts,
                     s16 count);
void GuideSetStreamTop(s32 top);
void GuideStepStream(void);
s32 GuideStreamBusy(s16 poll);

#endif
