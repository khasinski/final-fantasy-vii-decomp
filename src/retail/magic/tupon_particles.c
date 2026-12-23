//! PSYQ=3.3 CC1=2.6.3
#include "effect.h"

#define PARTICLE_COUNT 300
#define CURRENT_EFFECT (&g_BattleEffectSlots[g_BattleEffectCursor])

typedef struct {
    s16 startFrame;
    s16 frame;
    s16 pad4[12];
} MagicParticle;

typedef struct {
    s16 startFrame;
    s16 frame;
    s16 pad4[14];
} MagicTuponEffect;

extern MagicTuponEffect g_BattleEffectSlots[];
extern void (*g_MagicParticleTasks[PARTICLE_COUNT])(MagicParticle*);
extern MagicParticle g_MagicParticles[PARTICLE_COUNT];

void MagicUpdateParticles(void) {
    MagicTuponEffect* effect = CURRENT_EFFECT;
    s32 count;
    s32 i;

    count = 0;
    for (i = 0; i < PARTICLE_COUNT; i++) {
        if (g_MagicParticleTasks[i] != 0) {
            g_MagicParticleTasks[i](&g_MagicParticles[i]);
            if (g_MagicParticles[i].startFrame == EFFECT_DONE) {
                g_MagicParticleTasks[i] = 0;
            } else {
                count++;
            }
        }
    }
    if (count == 0 && g_BattleEffectCount < 2) {
        effect->startFrame = EFFECT_DONE;
    }
}
