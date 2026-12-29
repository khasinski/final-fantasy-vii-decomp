//! PSYQ=3.5
//! GUIDE: PSYQ=4.0 CC1=2.6.3 O=1 G=8 COMM=true
//! SAMPLER: PSYQ=3.3
// Provenance: psyz (decomp/src/libgte/geo_01.c), see docs/sdk-sources.md.

extern short rsin_tbl[];

int rcos(int a) {
    if (a < 0) {
        a = -a;
    }
    a &= 0xFFF;

    if (a <= 0x800) {
        if (a <= 0x400) {
            return rsin_tbl[0x400 - a];
        } else {
            return -rsin_tbl[a - 0x400];
        }
    } else {
        if (a <= 0xC00) {
            return -rsin_tbl[0xC00 - a];
        } else {
            return rsin_tbl[a - 0xC00];
        }
    }
}
