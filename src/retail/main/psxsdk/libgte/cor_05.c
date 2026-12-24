//! PSYQ=3.5
// Provenance: ridge-racer-type-4-decomp (src/main/PAL/psyq/libgte/gtecord.c), see docs/sdk-sources.md.
// Note: csqrt_1 (340 B) from COR_05.OBJ is not yet matched and lives in nonmatching/sdk/libgte/csqrt_1.c.

int Lzc(int data);
int csqrt_1(int arg0);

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
