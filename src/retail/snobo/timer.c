//! PSYQ=3.6 CC1=2.6.3 COMM=true

#include "region.h"
#include "run_time.h"
#include "prims.h"
#include <libgte.h>
#include <libgpu.h>

#if defined(SNOW_PAL) || defined(SNOW_SECOND_COURSE)
#define SNOW_TIMER_STEP
#endif

// The powers of two, with a decimal digit in every four bits. The last two have too many digits and are missing.
u16 g_SnowBitTable[16] = {
    0x0001, 0x0002, 0x0004, 0x0008, 0x0016, 0x0032, 0x0064, 0x0128,
    0x0256, 0x0512, 0x1024, 0x2048, 0x4096, 0x8192,
};

u16 SnowAddBcd(u16 lhs, u16 rhs);

void SnowInitHud(void) { SetDrawMode(&g_SnowHudMode, 1, 0, GetTPage(0, 0, 0x180, 0x100), NULL); }

#ifdef SNOW_TIMER_STEP
// Advances the clock. The step has a decimal digit in every four bits.
SnowTime SnowTickTimer(SnowTime time, u16 step) {
    u16 digit;

    digit = time.digits.tenThousandths + (step & 0xF);
    step >>= 4;
    if (digit >= 10) {
        digit -= 10;
        step++;
    }
    time.digits.tenThousandths = digit;
    digit = time.digits.thousandths + (step & 0xF);
    step >>= 4;
    if (digit >= 10) {
        digit -= 10;
        step++;
    }
    time.digits.thousandths = digit;
    time.digits.hundredths += step;
#else
// Advances the clock by a sixtieth of a second.
SnowTime SnowTickTimer(SnowTime time) {
    u32 digit;
    s32 carry;

    digit = time.digits.tenThousandths + 7;
    if (digit >= 10) {
        digit -= 10;
        carry = 7;
    } else {
        carry = 6;
    }
    time.digits.tenThousandths = digit;
    digit = time.digits.thousandths + carry;
    carry = 1;
    if (digit >= 10) {
        digit -= 10;
        carry = 2;
    }
    time.digits.thousandths = digit;
    time.digits.hundredths += carry;
#endif
    if (time.digits.hundredths >= 10) {
        time.digits.hundredths -= 10;
        time.digits.tenths++;
        if (time.digits.tenths >= 10) {
            time.digits.tenths -= 10;
            time.digits.seconds++;
            if (time.digits.seconds >= 10) {
                time.digits.seconds -= 10;
                time.digits.tensOfSeconds++;
                if (time.digits.tensOfSeconds >= 6) {
                    time.digits.tensOfSeconds -= 6;
                    time.digits.minutes++;
                    if (time.digits.minutes >= 10) {
                        time.digits.minutes -= 10;
                        time.digits.tensOfMinutes++;
                        if (time.digits.tensOfMinutes >= 10) {
#ifdef SNOW_TIMER_STEP
                            time.value = 0x99999999;
#else
                            time.digits.tensOfMinutes = 0;
#endif
                        }
                    }
                }
            }
        }
    }
    return time;
}

// Converts a number to decimal digits of four bits each.
u16 SnowToBcd(u16 value) {
    u16 res;
    u16* tbl;

    res = 0;
    tbl = g_SnowBitTable;
    while (value != 0) {
        if (value & 1) {
            res = SnowAddBcd(res, *tbl);
        }
        value >>= 1;
        tbl++;
    }
    return res;
}

// Add four packed decimal digits. A carry past the thousands digit is discarded.
u16 SnowAddBcd(u16 lhs, u16 rhs) {
    u16 result = 0;
    u16 carry = 0;
    s16 shift;

    for (shift = 0; shift <= 12; shift += 4) {
        u16 digit = ((lhs >> shift) & 15) + ((rhs >> shift) & 15) + carry;
        if (digit >= 10) {
            digit -= 10;
            carry = 1;
        } else {
            carry = 0;
        }
        result |= digit << shift;
    }
    return result;
}
