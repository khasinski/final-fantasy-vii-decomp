//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

typedef struct HadesPoolStartSlot {
    s16 state;
    s16 frame;
    s16 pad[14];
} HadesPoolStartSlot;

typedef struct HadesParticle24 {
    s16 active;
    u8 pad02[0x16];
} HadesParticle24;

typedef struct HadesParticle32 {
    s16 active;
    u8 pad02[0x1E];
} HadesParticle32;

typedef struct HadesParticlePool {
    HadesParticle24 groupA[1500];
    HadesParticle24 groupB[200];
    HadesParticle32 groupC[300];
} HadesParticlePool;

extern HadesPoolStartSlot g_BattleEffectSlots[];
extern HadesParticlePool* g_MagicHadesPool;

void MagicHadesEmberUpdate(void);
void MagicHadesSparkAUpdate(void);
void MagicHadesSparkBUpdate(void);

void MagicHadesEmberStart(void) {
    HadesPoolStartSlot* slot;
    s32 i;

    if (g_BattlePaused == 0) {
        slot = &g_BattleEffectSlots[g_BattleEffectCursor];
        if (slot->frame == 2) {
            BattleEffectRegister(MagicHadesEmberUpdate);
            for (i = 429; i >= 0; i--) {
                g_MagicHadesPool->groupA[i].active = 0;
            }
            slot->state = EFFECT_DONE;
        }
        slot->frame++;
    }
}

void MagicHadesSparkAStart(void) {
    HadesPoolStartSlot* slot;
    s32 i;

    if (g_BattlePaused == 0) {
        slot = &g_BattleEffectSlots[g_BattleEffectCursor];
        if (slot->frame == 2) {
            BattleEffectRegister(MagicHadesSparkAUpdate);
            for (i = 299; i >= 0; i--) {
                g_MagicHadesPool->groupC[i].active = 0;
            }
            slot->state = EFFECT_DONE;
        }
        slot->frame++;
    }
}

void MagicHadesSparkBStart(void) {
    HadesPoolStartSlot* slot;
    s32 i;

    if (g_BattlePaused == 0) {
        slot = &g_BattleEffectSlots[g_BattleEffectCursor];
        if (slot->frame == 2) {
            BattleEffectRegister(MagicHadesSparkBUpdate);
            for (i = 299; i >= 0; i--) {
                g_MagicHadesPool->groupC[i].active = 0;
            }
            slot->state = EFFECT_DONE;
        }
        slot->frame++;
    }
}
