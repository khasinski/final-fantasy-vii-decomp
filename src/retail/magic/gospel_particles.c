//! PSYQ=3.3 CC1=2.6.3
#include "gospel.h"

extern MagicParticleTask g_MagicParticleTasks[PARTICLE_COUNT];
extern MagicParticle g_MagicParticles[PARTICLE_COUNT];

void MagicClearParticles(void) {
    s32 i;

    for (i = 0; i < PARTICLE_COUNT; i++) {
        g_MagicParticleTasks[i] = NULL;
    }
}

MagicParticle* MagicAddParticle(MagicParticleTask task) {
    s32 i;

    for (i = 0; i < PARTICLE_COUNT; i++) {
        if (g_MagicParticleTasks[i] == NULL) {
            g_MagicParticleTasks[i] = task;
            g_MagicParticles[i].startFrame = 0;
            g_MagicParticles[i].frame = 0;
            return &g_MagicParticles[i];
        }
    }
    return NULL;
}

void MagicUpdateParticles(void) {
    MagicGospelEffect* effect = CURRENT_EFFECT;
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
