#ifndef GUIDE_CHUNKS_H
#define GUIDE_CHUNKS_H

#include "guide.h"

typedef union {
    struct {
        s32 remaining;
        s16 end;
        s16 unpackedSize;
    } header;
    u8 bytes[1024];
} GuideChunk;

void GuideBeginStream(u8* output);
s32 GuideUnpackChunk(GuideChunk* chunk);

#endif
