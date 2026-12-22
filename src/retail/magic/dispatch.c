//! PSYQ=3.3 CC1=2.6.3

#include <common.h>

void MagicStart(s32 targetMask, s32 caster);

// Both arguments are forwarded in the incoming registers. Some overlays
// additionally return a pointer to a block of overlay data.
#ifdef MAGIC_RETURN_DATA
extern u8 g_MagicEntryData[];

void* MagicDispatch(s32 targetMask, s32 caster) {
    MagicStart(targetMask, caster);
    return g_MagicEntryData;
}
#else
void MagicDispatch(s32 targetMask, s32 caster) { MagicStart(targetMask, caster); }
#endif
