//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct KujataWaveSlot {
    s16 state;
    s16 frame;
    s16 pad[14];
} KujataWaveSlot;

extern KujataWaveSlot g_BattleEffectSlots[];
extern void MagicKujataWaveTick(void);

void MagicKujataSpawnWave(s32 delay) {
    g_BattleEffectSlots[BattleEffectRegister(MagicKujataWaveTick)].state = delay;
}
