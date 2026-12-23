//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

extern s16 g_MagicSatanLookup[];

s32 MagicSatanReadVal(s16** cursor) {
    s32 val = *(*cursor)++;

    if (val < 0) {
        val = g_MagicSatanLookup[-val];
    }
    return val;
}
