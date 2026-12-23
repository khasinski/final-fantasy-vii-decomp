//! PSYQ=3.3 CC1=2.6.3
#include "reazer.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[14];
} ReazerSlot;

extern ReazerSlot g_BattleEffectSlots[];

void MagicStartReazer(s32 targetMask, s32 casterIndex) {
    s32 i;
    s32 count;

    g_MagicFlipSlot = &g_BattleEffectSlots[BattleEffectRegister(MagicFlipReazerPage)];
    BattleSetLoadTimToVram(g_MagicTimData, 0, 0, 0);
    for (i = 0, count = 0; i < 10; i++) {
        if ((targetMask >> i) & 1) {
            count++;
            if (count == 1) {
                g_MagicTargetIndex = i;
            }
        }
    }
    g_MagicCasterIndex = casterIndex;
    g_MagicPhase = 0;
    g_MagicBeamTimer0 = 0;
    g_MagicBeamTimer1 = 0;
    BattleEffectRegister(MagicSetupBeam);
    BattleAkaoCommand(0x28, BattleEntityGetStereoPan(targetMask), 0x62);
}
