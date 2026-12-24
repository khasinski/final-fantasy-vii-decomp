//! PSYQ=3.5
// Provenance: ridge-racer-type-4-decomp (src/main/PAL/psyq/libgte/gtecord.c), see docs/sdk-sources.md.

int Lzc(int data);
int csqrt_1(int value);

int csqrt_1(int value) {
    int x[8];
    int y[8];
    int i;
    int a;

    x[1] = value + 0x5D50AD;
    y[1] = value - 0x5D50AD;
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
            if (y[4] >= 0) {
                a = x[4];
                x[4] = a - (y[4] >> 4);
                y[4] = y[4] - (a >> 4);
                if (y[4] >= 0) {
                    x[5] = x[4] - (y[4] >> 4);
                    y[5] = y[4] - (x[4] >> 4);
                } else {
                    x[5] = x[4] + (y[4] >> 4);
                    y[5] = y[4] + (x[4] >> 4);
                }
            } else {
                a = x[4];
                x[4] = (y[4] >> 4) + a;
                y[4] = y[4] + (a >> 4);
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

int csqrt(int a0) {
    int t, s, a;
    if (a0 == 0)
        return 0;
    t = 8 - Lzc(a0);
    if (t >= 0) {
        s = t >> 1;
        a = a0 >> (s * 2);
    } else {
        s = (t >> 1) + 1;
        a = a0 << -(s * 2);
    }
    s -= 6;
    if (s >= 0)
        return csqrt_1(a) << s;
    return csqrt_1(a) >> -s;
}
