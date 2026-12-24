//! PSYQ=3.3 CC1=2.6.3

#include <common.h>

void MagicStart(s32 targets, s32 caster);

// Like dispatch.c, but with a result.
s32 MagicDispatch(s32 targets, s32 caster) {
    MagicStart(targets, caster);
    return 0;
}
