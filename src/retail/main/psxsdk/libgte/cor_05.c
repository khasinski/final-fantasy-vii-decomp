//! PSYQ=3.5
// Provenance: written here from the disassembly, see docs/sdk-sources.md.

#include <psxsdk/libgte.h>

extern long Lzc(long data);

long csqrt_1(long a) {
    long x[8];
    long y[8];
    long i;

    x[1] = a + 0x5d50ad;
    y[1] = a - 0x5d50ad;

    for (i = 1; i < 7; i++) {
        if (i != 4) {
            if (y[i] >= 0) {
                x[i + 1] = x[i] - (y[i] >> i);
                y[i + 1] = y[i] - (x[i] >> i);
            } else {
                x[i + 1] = x[i] + (y[i] >> i);
                y[i + 1] = y[i] + (x[i] >> i);
            }
        } else {
            long tx;

            if (y[4] >= 0) {
                tx = x[4];
                x[4] = tx - (y[4] >> 4);
                y[4] = y[4] - (tx >> 4);
                if (y[4] >= 0) {
                    x[5] = x[4] - (y[4] >> 4);
                    y[5] = y[4] - (x[4] >> 4);
                } else {
                    x[5] = x[4] + (y[4] >> 4);
                    y[5] = y[4] + (x[4] >> 4);
                }
            } else {
                tx = x[4];
                x[4] = x[4] + (y[4] >> 4);
                y[4] = y[4] + (tx >> 4);
                if (y[4] >= 0) {
                    x[5] = x[4] - (y[4] >> 4);
                    y[5] = y[4] - (x[4] >> 4);
                } else {
                    x[5] = x[4] + (y[4] >> 4);
                    y[5] = y[4] + (x[4] >> 4);
                }
            }
        }
    }

    return x[7];
}

long SquareRoot12(long a) {
    long d;
    long s;
    long b;
    long r;

    if (a == 0) {
        return 0;
    }

    d = 8 - Lzc(a);
    if (d >= 0) {
        s = d >> 1;
        b = a >> (s << 1);
    } else {
        s = (d >> 1) + 1;
        b = a << -(s << 1);
    }

    s -= 6;
    if (s < 0) {
        r = csqrt_1(b) >> -s;
    } else {
        r = csqrt_1(b) << s;
    }
    return r;
}
