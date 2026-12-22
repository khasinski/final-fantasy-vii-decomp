//! PSYQ=3.3 CC1=2.7.2 COMM=true

#include <common.h>

// Add four packed decimal digits. A carry past the thousands digit is discarded.
u16 SnowAddBcd(u16 lhs, u16 rhs) {
    u16 result = 0;
    u16 carry = 0;
    s16 shift;

    for (shift = 0; shift <= 12; shift += 4) {
        u16 digit = ((lhs >> shift) & 15) + ((rhs >> shift) & 15) + carry;
        if (digit >= 10) {
            digit += (u16)-10;
            carry = 1;
        } else {
            carry = 0;
        }
        result |= digit << shift;
    }
    return result;
}
