//! PSYQ=4.0 G=8 COMM=true O=1 CC1=2.6.3
#include "guide.h"

#define WINDOW 4096
#define BIAS (WINDOW - 18)
extern volatile s32 g_UnpackState;

// Packed page graphics use the output as the history ring. Copies can overlap.
s32 GuideUnpack(u32 size, u8* src, u8* dst) {
    u32 in = 0;
    u16 bits = 0;
    s32 out = 0;
    s32 i;
    s32 low;
    s32 length;
    s32 byte;
    s32 offset;
    s32 index;
    s32 cursor;
    u8* from;
    u8* to;

    while (in < size) {
        bits >>= 1;
        if (!(bits & 0x100)) {
            byte = src[in++];
            bits = byte | 0xFF00;
        }
        if (bits & 1) {
            byte = src[in++];
            dst[out++] = byte;
        } else {
            low = src[in++];
            length = src[in++];
            offset = low | ((length & 0xF0) << 4);
            length = (length & 15) + 3;
            cursor = out + BIAS;
            index = cursor & -WINDOW;
            index += offset;
            if (index >= cursor) {
                index -= WINDOW;
            }
            index -= BIAS;
            from = dst + index;
            to = dst + out;
            byte = *from++;
            *to++ = byte;
            byte = *from++;
            *to++ = byte;
            byte = *from++;
            *to++ = byte;
            for (i = 3; i < length; i++) {
                byte = *from++;
                *to++ = byte;
            }
            out += length;
        }
    }
    g_UnpackState = 0;
    return out;
}
