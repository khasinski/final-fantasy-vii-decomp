//! PSYQ=4.0 G=8 COMM=true O=1
#include "guide.h"

typedef union {
    struct {
        s32 remaining;
        s16 end;
        u16 unpackedSize;
    } header;
    u8 bytes[1024];
} GuideChunk;

u8* g_StreamOutput;
s32 g_StreamSize;
s32 g_ChunkIndex;
extern s16* g_ChunkCount;
extern s16* g_ChunkSizes;
extern volatile s32 g_UnpackState;

void GuideBeginStream(u8* output) {
    g_StreamOutput = output;
    g_StreamSize = 0;
    g_ChunkIndex = 1;
    g_UnpackState = 0;
}

s32 GuideStreamSize(void) { return g_StreamSize; }

// Each 1 KiB block starts a fresh flag byte, but the history spans the entire stream.
s32 GuideUnpackChunk(GuideChunk* chunk) {
    s32 length = chunk->header.end - 8; // encoded length includes the header
    u8* streamEnd;
    u8* dst;
    s32 out;
    s32 pos;
    u16 bits;
    s32 offset;
    s32 extra;
    s32 cursor;
    s32 index;
    u8* from;
    u8* to;

    streamEnd = chunk->bytes + length;
    streamEnd += 8;
    dst = g_StreamOutput;
    out = g_StreamSize;
    pos = -length;
    bits = 0;
    while (pos) {
        bits >>= 1;
        if (!(bits & 0x100)) {
            bits = streamEnd[pos++] | 0xFF00;
        }
        if (bits & 1) {
            u8 value = streamEnd[pos++];
            dst[out++] = value;
        } else {
            offset = streamEnd[pos++];
            extra = streamEnd[pos++];
            offset |= (extra & 0xF0) << 4;
            extra &= 15;
            cursor = out + 4078;
            index = (cursor & -4096) + offset;
            if (index >= cursor) {
                index -= 4096;
            }
            index -= 4078;
            from = dst + index;
            to = dst + out;
            out += 3 + extra;
            *to = *from;
            to++;
            from++;
            *to = *from;
            to++;
            from++;
            *to = *from;
            to++;
            from++;
            while (extra) {
                *to = *from;
                to++;
                from++;
                extra--;
            }
        }
    }
    // The original reads the word and immediately writes the same value back.
    index = g_UnpackState;
    g_UnpackState = index;
    if (g_ChunkCount) {
        g_ChunkCount[g_ChunkIndex] = 0;
        g_ChunkSizes[g_ChunkIndex] = out - g_StreamSize;
        g_ChunkIndex++;
        *g_ChunkCount = g_ChunkIndex - 1;
    }
    g_StreamSize = out;
    return chunk->header.remaining - 1;
}
