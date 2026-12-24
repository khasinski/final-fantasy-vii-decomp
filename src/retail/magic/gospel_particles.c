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

#define POOL_EFFECT MagicGospelEffect
#include "particle_pool.c"
