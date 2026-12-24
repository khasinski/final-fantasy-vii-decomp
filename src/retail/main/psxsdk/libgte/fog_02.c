//! PSYQ=3.5
// Provenance: written here from the disassembly, see docs/sdk-sources.md.

#include <psxsdk/libgte.h>

extern void SetDQA(long iDQA);
extern void SetDQB(long iDQB);

void SetFogNearFar(long a, long b, long h) {
    long d = b - a;
    long dqa;
    long dqb;
    long t1;
    long t2;

    if (d < 100) {
        return;
    }

    t1 = (-a * b) / d;
    t2 = (b << 12) / d;
    dqa = (t1 << 8) / h;
    dqb = t2 << 12;

    if (dqa < -32768) {
        dqa = -32768;
    }
    if (dqa > 32767) {
        dqa = 32767;
    }

    SetDQA(dqa);
    SetDQB(dqb);
}
