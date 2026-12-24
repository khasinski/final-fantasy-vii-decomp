//! PSYQ=3.3 CC1=2.6.3
#include <common.h>

void MagicStart(s32 targetMask, s32 caster);

// For overlays that return a pointer, but have no data of their own.
void* MagicDispatch(s32 targetMask, s32 caster) {
    MagicStart(targetMask, caster);
    return NULL;
}
