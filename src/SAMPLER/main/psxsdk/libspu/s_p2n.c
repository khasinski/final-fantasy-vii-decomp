//! PSYQ=3.3
#include "common.h"

int _spu_pitch2note(u16 center, u16 centerFine, u16 pitch) {
    int bit = 0;
    int delta, step, semitones, frac, note, fine, i, totalFine;

    for (i = 0; i < 16; i++) {
        if ((pitch >> i) & 1) {
            bit = i;
        }
    }
    // This SDK linearly interpolates within each octave.
    step = 1 << (bit + 1);
    step -= 1 << bit;
    delta = pitch - (1 << bit);
    semitones = delta * 12 / step;
    delta -= step * semitones / 12;
    frac = delta * 12 * 128 / step;
    note = center + (bit - 12) * 12 + semitones;
    totalFine = centerFine + frac;
    fine = totalFine % 128;
    note += totalFine >= 128;
    if (note >= 0) {
        if (note < 128) {
            return (note << 8) | fine;
        }
    }
    return -1;
}
