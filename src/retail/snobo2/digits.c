//! PSYQ=3.6 CC1=2.6.3 COMM=true
#include <common.h>

// Seven packed digits in pairs followed by a group of three. Leave both separators in place.
void SnowWriteDigits(u8* dst, u32 value, s32 zero) {
    dst[0] = zero + (value >> 28);
    dst[1] = zero + ((value >> 24) & 15);
    dst[3] = zero + ((value >> 20) & 15);
    dst[4] = zero + ((value >> 16) & 15);
    dst[6] = zero + ((value >> 12) & 15);
    dst[7] = zero + ((value >> 8) & 15);
    dst[8] = zero + ((value >> 4) & 15);
}
