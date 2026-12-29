#ifndef GUIDE_STREAM_H
#define GUIDE_STREAM_H

#include "guide.h"
#include <libgpu.h>

// A part of the film and the place on the screen where it goes. All values are pixels.
typedef struct {
    s16 x, y, width, height;
    s16 screenX, screenY;
    s16 visible;
} GuideStreamPart;

typedef struct {
    u_long* runs[2];
    s32 runsIndex;
    u8* pixels;
    RECT frame[2];
    s32 frameIndex;
    RECT slice;
    s32 frameDone;
} GuideDecoder;

extern s16 g_StreamDone;

void GuideStopStream(void);
void GuideInitDecoder(GuideDecoder* decoder, s32 x0, s32 y0, s32 x1, s32 y1);
void GuideStartStream(CdlLOC* position, s32 start, s32 end, void (*onSlice)(void), void (*onEnd)(void));
void GuideShowSlice(void);
s32 GuideDecodeFrame(GuideDecoder* decoder);
u_long* GuideNextFrame(GuideDecoder* decoder);
void GuideWaitForFrame(GuideDecoder* decoder, s32 mode);
void GuideReadStream(CdlLOC* position);

void GuideOpenStream(char* path, s32 start, s32 end, s32 rgb24, u8* buffer, s32 skipButtons, GuideStreamPart* parts,
                     s16 count);
void GuideSetStreamTop(s32 top);
void GuideStepStream(void);
s32 GuideStreamBusy(s16 poll);

#endif
