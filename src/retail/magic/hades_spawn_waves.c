//! PSYQ=3.3 CC1=2.6.3
#include "hades.h"

typedef struct {
    s16 state;
    s16 frame;
    s16 pad04[5];
    s16 timer;
    s16 pad10[6];
    s16 index;
    s16 pad1E;
} HadesWaveEffect;

extern HadesWaveEffect g_BattleEffectSlots[];

void MagicSpawnWaves(void) {
    HadesWaveEffect* slot;
    HadesWaveEffect* child;
    s32 i;

    if (!g_BattlePaused) {
        slot = &g_BattleEffectSlots[g_BattleEffectCursor];
        for (i = 0; i < 2; i++) {
            if (slot->frame == g_MagicWaveFrames[i]) {
                child = &g_BattleEffectSlots[BattleEffectRegister(MagicUpdateWave)];
                child->timer = 0;
                child->index = i;
                g_MagicRingBufs[i].head = g_MagicRingBufs[i].tail = g_MagicRingBufs[i].count = 0;
                g_MagicRingBufs[i].capacity = 44;
            }
        }
        if (slot->frame >= g_MagicWaveFrames[1]) {
            slot->state = EFFECT_DONE;
        }
        slot->frame++;
    }
}
