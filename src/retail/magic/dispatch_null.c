//! PSYQ=3.3 CC1=2.6.3
#include <common.h>

void MagicStart(s32 targetMask, s32 caster);

// This overlay has no data of its own to return.
void* MagicDispatch(s32 targetMask, s32 caster) {
    MagicStart(targetMask, caster);
    return NULL;
}
