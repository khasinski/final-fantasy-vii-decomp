//! PSYQ=3.5 G=8 COMM=true O=1
#include "file.h"

#define FROM_BCD(value) (((value) >> 4) * 10 + ((value) & 15))
#define TO_BCD(value) (((value) / 10) * 16 + (value) % 10)

// Advance an absolute CD position at 75 sectors per second. The track byte is left alone.
void GuideAdvancePosition(CdlLOC* pos, s32 sectors) {
    s32 frame, second, minute;
    s32 carry, minutes, frames, seconds, bcd;
    u8 value;

    value = pos->sector;
    frame = FROM_BCD(value);
    value = pos->second;
    second = FROM_BCD(value);
    value = pos->minute;
    minute = FROM_BCD(value);

    frames = frame + sectors;
    if (frames >= 75) {
        frame = frames / 75;
        carry = frame;
        frame = frames % 75;
        seconds = second + carry;
        if (seconds >= 60) {
            second = seconds / 60;
            minutes = second;
            second = seconds % 60;
            minute += minutes;
        } else {
            second = seconds;
        }
    } else {
        frame = frames;
    }

    // Separate temporaries preserve the register allocation of the BCD conversions.
    bcd = frame;
    pos->sector = TO_BCD(bcd);
    bcd = second / 10;
    bcd *= 16;
    pos->second = bcd + second % 10;
    pos->minute = TO_BCD(minute);
}
