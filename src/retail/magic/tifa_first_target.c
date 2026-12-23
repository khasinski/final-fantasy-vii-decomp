//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

s32 MagicTifaFirstTarget(s32 mask) {
    s32 i;
    s32 count;
    s32 result;

    for (i = 0, count = 0; i < NUM_BATTLE_ACTOR; i++) {
        if ((mask >> i) & 1) {
            count++;
            if (count == 1) {
                result = i;
            }
        }
    }
    return result;
}
