//! PSYQ=3.5 G=8 COMM=true
#include "file.h"

s32 GuideHostRead(s32 mode, s32 file, s32 count, u8* dst);

// The host accepts at most 32 KiB per request. A short read ends the transfer.
s32 GuideReadBlock(s32 file, u8* dst, u32 size) {
    s32 total = 0;
    s32 count, read;

    while (size) {
        count = size <= 0x8000 ? size : 0x8000;
        read = GuideHostRead(0, file, count, dst);
        if (read == -1) {
            return -1;
        }
        total += read;
        dst += read;
        size -= read;
        if (read < count) {
            return total;
        }
    }
    return total;
}
