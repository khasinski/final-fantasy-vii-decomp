//! PSYQ=3.3 CC1=2.6.3
#include "odin1.h"

extern MagicParticle* g_MagicParticles;
extern void (*g_MagicParticleHandlers[PARTICLE_COUNT])(MagicParticle* particle);

void MagicInitParticles(void) {
    s32 i;

    for (i = PARTICLE_COUNT - 1; i >= 0; i--) {
        g_MagicParticleHandlers[i] = NULL;
    }
}

MagicParticle* MagicAddParticle(void (*handler)(MagicParticle* particle)) {
    s32 i;
    MagicParticle* particle;

    for (i = 0, particle = g_MagicParticles; i < PARTICLE_COUNT; i++) {
        if (g_MagicParticleHandlers[i] == NULL) {
            g_MagicParticleHandlers[i] = handler;
            particle->startFrame = 0;
            particle->frame = 0;
            return particle;
        }
        particle++;
    }
    return NULL;
}

// Goes on until nothing else needs the particles.
void MagicUpdateParticles(void) {
    MagicOdinEffect* effect = CURRENT_EFFECT;
    s32 count = 0;
    s32 i;

    for (i = 0; i < PARTICLE_COUNT; i++) {
        if (g_MagicParticleHandlers[i] != NULL) {
            g_MagicParticleHandlers[i](&g_MagicParticles[i]);
            if (g_MagicParticles[i].startFrame == EFFECT_DONE) {
                g_MagicParticleHandlers[i] = NULL;
            } else {
                count++;
            }
        }
    }
    if (count == 0 && g_BattleEffectCount < 2) {
        effect->startFrame = EFFECT_DONE;
    }
}
