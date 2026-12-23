//! PSYQ=3.3 CC1=2.6.3
#include "vahamut0.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[14];
} Vahamut0RingSpawnEffect;

extern Vahamut0RingSpawnEffect g_BattleEffectSlots[];

void MagicSpawnVahamutRings(void) {
    Vahamut0RingSpawnEffect* slot = &g_BattleEffectSlots[g_BattleEffectCursor];

    if (!g_BattlePaused) {
        g_MagicRingAccum += 4 + ((((slot->frame << 12) / 65) * 124) >> 12);
        while (g_MagicRingAccum >= 0x100) {
            BattleEffectRegister(MagicUpdateRing);
            g_MagicRingAccum -= 0x100;
        }
        slot->frame++;
        if (slot->frame >= 65) {
            slot->state = -1;
        }
    }
}
